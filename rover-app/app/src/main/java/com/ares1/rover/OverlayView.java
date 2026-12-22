package com.ares1.rover;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.View;
import java.util.ArrayList;
import java.util.List;

/**
 * Transparent Material-styled bounding box overlay for ML Kit Face + Mood detections.
 */
public class OverlayView extends View {
    public static class FaceBox {
        public final RectF rect;
        public final String label;

        public FaceBox(RectF rect, String label) {
            this.rect = rect;
            this.label = label;
        }
    }

    private final Paint boxPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint bgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final List<FaceBox> faces = new ArrayList<>();
    private int imageWidth = 1;
    private int imageHeight = 1;

    public OverlayView(Context context, AttributeSet attrs) {
        super(context, attrs);
        boxPaint.setColor(Color.parseColor("#38BDF8"));
        boxPaint.setStyle(Paint.Style.STROKE);
        boxPaint.setStrokeWidth(5f);

        bgPaint.setColor(Color.parseColor("#E85D2A"));
        bgPaint.setStyle(Paint.Style.FILL);

        textPaint.setColor(Color.WHITE);
        textPaint.setTextSize(32f);
        textPaint.setFakeBoldText(true);
    }

    public void setResults(List<FaceBox> results, int imgW, int imgH) {
        faces.clear();
        if (results != null) faces.addAll(results);
        imageWidth = Math.max(1, imgW);
        imageHeight = Math.max(1, imgH);
        postInvalidate();
    }

    public void clear() {
        faces.clear();
        postInvalidate();
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        if (faces.isEmpty()) return;

        float sx = (float) getWidth() / imageWidth;
        float sy = (float) getHeight() / imageHeight;

        for (FaceBox box : faces) {
            RectF b = box.rect;
            RectF rect = new RectF(b.left * sx, b.top * sy, b.right * sx, b.bottom * sy);
            canvas.drawRoundRect(rect, 12f, 12f, boxPaint);

            float tw = textPaint.measureText(box.label) + 20f;
            float th = 42f;
            float top = Math.max(0f, rect.top - th);
            canvas.drawRoundRect(new RectF(rect.left, top, rect.left + tw, top + th), 8f, 8f, bgPaint);
            canvas.drawText(box.label, rect.left + 10f, top + 30f, textPaint);
        }
    }
}
