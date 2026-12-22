package com.ares1.rover;

import android.annotation.SuppressLint;
import android.content.SharedPreferences;
import android.content.res.ColorStateList;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.graphics.RectF;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;
import android.widget.EditText;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;
import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.appcompat.app.AppCompatActivity;
import com.google.android.gms.tasks.Task;
import com.google.android.gms.tasks.Tasks;
import com.google.android.material.button.MaterialButton;
import com.google.android.material.dialog.MaterialAlertDialogBuilder;
import com.google.mlkit.vision.common.InputImage;
import com.google.mlkit.vision.face.Face;
import com.google.mlkit.vision.face.FaceDetection;
import com.google.mlkit.vision.face.FaceDetector;
import com.google.mlkit.vision.face.FaceDetectorOptions;
import com.google.mlkit.vision.label.ImageLabel;
import com.google.mlkit.vision.label.ImageLabeler;
import com.google.mlkit.vision.label.ImageLabeling;
import com.google.mlkit.vision.label.defaults.ImageLabelerOptions;
import java.net.URL;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.Response;
import okhttp3.WebSocket;
import okhttp3.WebSocketListener;

public class MainActivity extends AppCompatActivity {
    private static final String PREFS = "ares1_prefs";
    private static final String DEFAULT_ROVER_IP = "192.168.4.1";
    private static final String DEFAULT_CAM_URL = "http://192.168.4.50:81/stream";

    private final Handler mainHandler = new Handler(Looper.getMainLooper());
    private final ExecutorService aiExecutor = Executors.newSingleThreadExecutor();
    private final OkHttpClient httpClient = new OkHttpClient.Builder()
            .connectTimeout(3, TimeUnit.SECONDS)
            .readTimeout(0, TimeUnit.MILLISECONDS)
            .build();

    private final MjpegStreamReader mjpegReader = new MjpegStreamReader();
    private FaceDetector faceDetector;
    private ImageLabeler imageLabeler;
    private WebSocket webSocket;

    private ImageView imgCam;
    private OverlayView overlayView;
    private TextView chipLink, chipClients, txtCamStatus, txtRoverIpDisplay, txtAiTags;
    private TextView txtLeftTrk, txtRightTrk, txtDriveMode;
    private MaterialButton btnFlash, btnAi;

    private String roverIp = DEFAULT_ROVER_IP;
    private String camUrl = DEFAULT_CAM_URL;
    private volatile boolean aiEnabled = false;
    private final AtomicBoolean aiBusy = new AtomicBoolean(false);
    private boolean flashOn = false;
    private String activeDriveCmd = null;
    private long lastTelemetryMs = 0;

    private final Runnable driveHeartbeat = new Runnable() {
        @Override
        public void run() {
            if (activeDriveCmd != null && webSocket != null) {
                webSocket.send(activeDriveCmd);
                mainHandler.postDelayed(this, 200);
            }
        }
    };

    private final Runnable linkWatchdog = new Runnable() {
        @Override
        public void run() {
            if (webSocket != null && (System.currentTimeMillis() - lastTelemetryMs > 1800)) {
                setLinkStatus(false, "● OFFLINE");
            }
            mainHandler.postDelayed(this, 600);
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        chipLink = findViewById(R.id.chipLink);
        chipClients = findViewById(R.id.chipClients);
        imgCam = findViewById(R.id.imgCam);
        overlayView = findViewById(R.id.overlayView);
        txtCamStatus = findViewById(R.id.txtCamStatus);
        txtAiTags = findViewById(R.id.txtAiTags);
        txtRoverIpDisplay = findViewById(R.id.txtRoverIpDisplay);
        txtLeftTrk = findViewById(R.id.txtLeftTrk);
        txtRightTrk = findViewById(R.id.txtRightTrk);
        txtDriveMode = findViewById(R.id.txtDriveMode);
        btnFlash = findViewById(R.id.btnFlash);
        btnAi = findViewById(R.id.btnAi);

        SharedPreferences prefs = getSharedPreferences(PREFS, MODE_PRIVATE);
        roverIp = prefs.getString("rover_ip", DEFAULT_ROVER_IP);
        camUrl = prefs.getString("cam_url", DEFAULT_CAM_URL);
        txtRoverIpDisplay.setText(roverIp);

        findViewById(R.id.btnSettings).setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
            showSettingsDialog();
        });

        findViewById(R.id.btnConnect).setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
            connectWebSocket();
            startCameraStream();
        });

        btnFlash.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
            toggleFlash();
        });

        btnAi.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
            toggleAi();
        });

        findViewById(R.id.btnStopMid).setOnClickListener(this::emergencyStop);
        findViewById(R.id.btnEStop).setOnClickListener(this::emergencyStop);

        bindHoldButton(R.id.btnArcL, 0, 1);
        bindHoldButton(R.id.btnFwd, 1, 1);
        bindHoldButton(R.id.btnArcR, 1, 0);
        bindHoldButton(R.id.btnSpinL, -1, 1);
        bindHoldButton(R.id.btnSpinR, 1, -1);
        bindHoldButton(R.id.btnRevL, 0, -1);
        bindHoldButton(R.id.btnRev, -1, -1);
        bindHoldButton(R.id.btnRevR, -1, 0);

        faceDetector = FaceDetection.getClient(new FaceDetectorOptions.Builder()
                .setPerformanceMode(FaceDetectorOptions.PERFORMANCE_MODE_FAST)
                .setClassificationMode(FaceDetectorOptions.CLASSIFICATION_MODE_ALL)
                .build());
        imageLabeler = ImageLabeling.getClient(new ImageLabelerOptions.Builder()
                .setConfidenceThreshold(0.55f)
                .build());

        connectWebSocket();
        startCameraStream();
        mainHandler.postDelayed(linkWatchdog, 600);
    }

    private void showSettingsDialog() {
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        int pad = (int) (20 * getResources().getDisplayMetrics().density);
        layout.setPadding(pad, pad / 2, pad, 0);

        EditText edtIp = new EditText(this);
        edtIp.setHint("Rover IP (192.168.4.1)");
        edtIp.setText(roverIp);
        layout.addView(edtIp);

        EditText edtCam = new EditText(this);
        edtCam.setHint("Cam URL (http://192.168.4.50:81/stream)");
        edtCam.setText(camUrl);
        layout.addView(edtCam);

        new MaterialAlertDialogBuilder(this)
                .setTitle("ARES-1 Network Settings")
                .setView(layout)
                .setPositiveButton("Save & Link", (d, w) -> {
                    String ip = edtIp.getText().toString().trim();
                    String cam = edtCam.getText().toString().trim();
                    roverIp = ip.isEmpty() ? DEFAULT_ROVER_IP : ip;
                    camUrl = cam.isEmpty() ? DEFAULT_CAM_URL : cam;
                    txtRoverIpDisplay.setText(roverIp);
                    getSharedPreferences(PREFS, MODE_PRIVATE).edit()
                            .putString("rover_ip", roverIp)
                            .putString("cam_url", camUrl)
                            .apply();
                    connectWebSocket();
                    startCameraStream();
                })
                .setNegativeButton("Cancel", null)
                .show();
    }

    @SuppressLint("ClickableViewAccessibility")
    private void bindHoldButton(int id, int left, int right) {
        View btn = findViewById(id);
        btn.setOnTouchListener((v, event) -> {
            int action = event.getAction();
            if (action == MotionEvent.ACTION_DOWN) {
                v.setPressed(true);
                v.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
                sendDrive(left, right);
                mainHandler.removeCallbacks(driveHeartbeat);
                mainHandler.postDelayed(driveHeartbeat, 200);
                return true;
            } else if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_CANCEL) {
                v.setPressed(false);
                releaseDrive();
                return true;
            }
            return false;
        });
    }

    private void sendDrive(int l, int r) {
        activeDriveCmd = "D:" + l + "," + r;
        if (webSocket != null) webSocket.send(activeDriveCmd);
        updateTrackUi(l, r);
    }

    private void releaseDrive() {
        mainHandler.removeCallbacks(driveHeartbeat);
        activeDriveCmd = null;
        if (webSocket != null) webSocket.send("D:0,0");
        updateTrackUi(0, 0);
    }

    private void emergencyStop(View v) {
        v.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
        mainHandler.removeCallbacks(driveHeartbeat);
        activeDriveCmd = null;
        if (webSocket != null) webSocket.send("X");
        updateTrackUi(0, 0);
    }

    private void updateTrackUi(int l, int r) {
        txtLeftTrk.setText("L: " + (l > 0 ? "FWD" : l < 0 ? "REV" : "STOP"));
        txtRightTrk.setText("R: " + (r > 0 ? "FWD" : r < 0 ? "REV" : "STOP"));
        String mode = "HALTED";
        if (l == 1 && r == 1) mode = "FORWARD";
        else if (l == -1 && r == -1) mode = "REVERSE";
        else if (l == -1 && r == 1) mode = "SPIN LEFT";
        else if (l == 1 && r == -1) mode = "SPIN RIGHT";
        else if (l == 0 && r == 1) mode = "ARC LEFT";
        else if (l == 1 && r == 0) mode = "ARC RIGHT";
        else if (l == 0 && r == -1) mode = "REV LEFT";
        else if (l == -1 && r == 0) mode = "REV RIGHT";
        txtDriveMode.setText(mode);
    }

    private void setLinkStatus(boolean online, String text) {
        mainHandler.post(() -> {
            chipLink.setText(text);
            chipLink.setTextColor(Color.parseColor(online ? "#86EFAC" : "#FCA5A5"));
            chipLink.setBackgroundColor(Color.parseColor(online ? "#163022" : "#2A1215"));
        });
    }

    private void connectWebSocket() {
        if (webSocket != null) {
            webSocket.cancel();
            webSocket = null;
        }
        setLinkStatus(false, "● LINKING");
        Request req = new Request.Builder().url("ws://" + roverIp + ":81/").build();
        webSocket = httpClient.newWebSocket(req, new WebSocketListener() {
            @Override
            public void onOpen(@NonNull WebSocket ws, @NonNull Response response) {
                lastTelemetryMs = System.currentTimeMillis();
                setLinkStatus(true, "● ONLINE");
            }

            @Override
            public void onMessage(@NonNull WebSocket ws, @NonNull String text) {
                if (text.startsWith("T:")) {
                    lastTelemetryMs = System.currentTimeMillis();
                    setLinkStatus(true, "● ONLINE");
                    String[] parts = text.substring(2).split(",");
                    if (parts.length >= 3) {
                        int l = Integer.parseInt(parts[0]);
                        int r = Integer.parseInt(parts[1]);
                        String clients = parts[2];
                        mainHandler.post(() -> {
                            updateTrackUi(l, r);
                            chipClients.setText(clients + " DEV");
                        });
                    }
                }
            }

            @Override
            public void onClosed(@NonNull WebSocket ws, int code, @NonNull String reason) {
                scheduleWsReconnect();
            }

            @Override
            public void onFailure(@NonNull WebSocket ws, @NonNull Throwable t, @Nullable Response response) {
                scheduleWsReconnect();
            }
        });
    }

    private void scheduleWsReconnect() {
        setLinkStatus(false, "● OFFLINE");
        mainHandler.postDelayed(this::connectWebSocket, 1800);
    }

    private void startCameraStream() {
        mainHandler.post(() -> {
            txtCamStatus.setVisibility(View.VISIBLE);
            txtCamStatus.setText("Connecting to camera...");
        });

        mjpegReader.start(camUrl, new MjpegStreamReader.Listener() {
            @Override
            public void onFrame(Bitmap bitmap) {
                mainHandler.post(() -> {
                    txtCamStatus.setVisibility(View.GONE);
                    imgCam.setImageBitmap(bitmap);
                });
                if (aiEnabled && aiBusy.compareAndSet(false, true)) {
                    aiExecutor.execute(() -> runDetection(bitmap));
                }
            }

            @Override
            public void onStreamError(String message) {
                mainHandler.post(() -> {
                    txtCamStatus.setVisibility(View.VISIBLE);
                    txtCamStatus.setText("Camera offline (" + message + ")");
                });
                mainHandler.postDelayed(() -> startCameraStream(), 2000);
            }
        });
    }

    private void runDetection(Bitmap bitmap) {
        long t0 = System.currentTimeMillis();
        InputImage img = InputImage.fromBitmap(bitmap, 0);
        Task<List<Face>> faceTask = faceDetector.process(img);
        Task<List<ImageLabel>> labelTask = imageLabeler.process(img);

        Tasks.whenAllComplete(faceTask, labelTask).addOnCompleteListener(aiExecutor, all -> {
            try {
                List<OverlayView.FaceBox> faceBoxes = new ArrayList<>();
                if (faceTask.isSuccessful() && faceTask.getResult() != null) {
                    for (Face f : faceTask.getResult()) {
                        Float smile = f.getSmilingProbability();
                        String mood = (smile != null && smile > 0.55f) ? "HAPPY" : "NEUTRAL";
                        faceBoxes.add(new OverlayView.FaceBox(new RectF(f.getBoundingBox()), "HUMAN • " + mood));
                    }
                }

                StringBuilder tags = new StringBuilder();
                if (labelTask.isSuccessful() && labelTask.getResult() != null) {
                    int count = 0;
                    for (ImageLabel lbl : labelTask.getResult()) {
                        if (count > 0) tags.append(" • ");
                        tags.append(lbl.getText());
                        if (++count >= 4) break;
                    }
                }

                long dt = System.currentTimeMillis() - t0;
                String tagStr = tags.toString();
                mainHandler.post(() -> {
                    if (aiEnabled) {
                        overlayView.setResults(faceBoxes, bitmap.getWidth(), bitmap.getHeight());
                        btnAi.setText("AI: " + dt + "ms");
                        if (!tagStr.isEmpty()) {
                            txtAiTags.setVisibility(View.VISIBLE);
                            txtAiTags.setText(tagStr);
                        } else {
                            txtAiTags.setVisibility(View.GONE);
                        }
                    }
                });
            } finally {
                aiBusy.set(false);
            }
        });
    }

    private void toggleAi() {
        aiEnabled = !aiEnabled;
        if (!aiEnabled) {
            overlayView.clear();
            txtAiTags.setVisibility(View.GONE);
            btnAi.setText("AI: Off");
            btnAi.setBackgroundTintList(ColorStateList.valueOf(Color.parseColor("#99181B20")));
        } else {
            btnAi.setText("AI: On");
            btnAi.setBackgroundTintList(ColorStateList.valueOf(Color.parseColor("#CC0F3A52")));
        }
    }

    private void toggleFlash() {
        flashOn = !flashOn;
        btnFlash.setText(flashOn ? "Flash: On" : "Flash: Off");
        btnFlash.setBackgroundTintList(ColorStateList.valueOf(Color.parseColor(flashOn ? "#CCE85D2A" : "#99181B20")));

        String camBase = "http://192.168.4.50";
        try {
            URL u = new URL(camUrl);
            camBase = u.getProtocol() + "://" + u.getHost();
        } catch (Exception ignored) {}

        String finalUrl = camBase + "/led?state=" + (flashOn ? "1" : "0");
        aiExecutor.execute(() -> {
            try {
                httpClient.newCall(new Request.Builder().url(finalUrl).build()).execute().close();
            } catch (Exception ignored) {}
        });
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        mainHandler.removeCallbacksAndMessages(null);
        mjpegReader.stop();
        if (faceDetector != null) faceDetector.close();
        if (imageLabeler != null) imageLabeler.close();
        if (webSocket != null) webSocket.cancel();
        aiExecutor.shutdownNow();
    }
}
