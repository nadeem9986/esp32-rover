package com.ares1.rover;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import java.io.BufferedInputStream;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;

/**
 * Lightweight native MJPEG (multipart/x-mixed-replace) frame reader.
 */
public class MjpegStreamReader {
    public interface Listener {
        void onFrame(Bitmap bitmap);
        void onStreamError(String message);
    }

    private volatile boolean running = false;
    private Thread worker;

    public void start(final String streamUrl, final Listener listener) {
        stop();
        running = true;
        worker = new Thread(() -> {
            HttpURLConnection conn = null;
            try {
                URL url = new URL(streamUrl);
                conn = (HttpURLConnection) url.openConnection();
                conn.setConnectTimeout(4000);
                conn.setReadTimeout(5000);
                conn.setDoInput(true);
                conn.connect();

                InputStream in = new BufferedInputStream(conn.getInputStream(), 32 * 1024);
                ByteArrayOutputStream frameBuf = new ByteArrayOutputStream(64 * 1024);

                int prev = -1;
                int curr;
                boolean inJpeg = false;

                while (running && (curr = in.read()) != -1) {
                    if (!inJpeg) {
                        if (prev == 0xFF && curr == 0xD8) {
                            inJpeg = true;
                            frameBuf.reset();
                            frameBuf.write(0xFF);
                            frameBuf.write(0xD8);
                        }
                    } else {
                        frameBuf.write(curr);
                        if (prev == 0xFF && curr == 0xD9) {
                            inJpeg = false;
                            byte[] jpeg = frameBuf.toByteArray();
                            Bitmap bmp = BitmapFactory.decodeByteArray(jpeg, 0, jpeg.length);
                            if (bmp != null && running) {
                                listener.onFrame(bmp);
                            }
                        }
                    }
                    prev = curr;
                }
                if (running) listener.onStreamError("Stream ended");
            } catch (Exception e) {
                if (running) listener.onStreamError(e.getMessage() != null ? e.getMessage() : "Connection failed");
            } finally {
                if (conn != null) conn.disconnect();
            }
        }, "MjpegReader");
        worker.start();
    }

    public void stop() {
        running = false;
        if (worker != null) {
            worker.interrupt();
            worker = null;
        }
    }
}
