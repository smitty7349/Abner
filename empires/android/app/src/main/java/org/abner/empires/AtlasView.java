package org.abner.empires;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.view.GestureDetector;
import android.view.MotionEvent;
import android.view.ScaleGestureDetector;
import android.view.View;

import org.json.JSONArray;
import org.json.JSONObject;

import java.util.Arrays;
import java.util.function.IntConsumer;

/** Pointy hex map. The camera is measured in hex radii, independent of pixel density. */
@android.annotation.SuppressLint("ViewConstructor") // Created with a required tile listener, never from XML.
final class AtlasView extends View {
    private static final float STEP = (float) Math.sqrt(3);
    private static final float ROW = 1.5f;
    private static final int STRIDE = 96, MAX_ROWS = 61;
    private static final int[] DY = {-1, 0, 1, 1, 0, -1};
    private static final int[] DX = {0, 1, 0, -1, -1, -1};

    static final class Cell {
        final int terrain, resource, owner, camp, pop, army, kind, workers, settlers;
        final int ship, vessel, improvement;
        final boolean road, capital, live;
        final String city;
        int shores, border, disputed, links;

        Cell(JSONObject tile) {
            live = tile.optBoolean("live");
            terrain = tile.optInt("terrain", 0);
            // Never draw present-day occupants or resources on a remembered tile.
            resource = live ? tile.optInt("resource", 0) : 0;
            owner = live ? tile.optInt("owner", -1) : -1;
            camp = live ? tile.optInt("camp", -1) : -1;
            army = live ? tile.optInt("army", 0) : 0;
            kind = tile.optInt("kind", 0);
            pop = live ? tile.optInt("pop", 0) : 0;
            workers = live ? tile.optInt("workers", 0) : 0;
            settlers = live ? tile.optInt("settlers", 0) : 0;
            ship = live ? tile.optInt("ship", -1) : -1;
            vessel = tile.optInt("vessel", -1);
            improvement = live ? tile.optInt("improvement", 0) : 0;
            road = live && tile.optBoolean("road");
            capital = tile.optBoolean("capital");
            city = pop > 0 ? tile.optString("name", "") + " " + pop : "";
        }
    }

    private final IntConsumer tap;
    private final Cell[] cells = new Cell[STRIDE * MAX_ROWS];
    private final AtlasArt art = new AtlasArt();
    private final Path outline = new Path();
    private final Paint fog = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final float density;
    private final GestureDetector gestures;
    private final ScaleGestureDetector pinch;
    private int cols, rows, selected = -1, pendingFocus = -1, pendingTap = -1;
    private float cx, cy, radius;
    private boolean fitted, multiple;
    private JSONArray bound;

    AtlasView(Context context, IntConsumer tap) {
        super(context);
        this.tap = tap;
        fog.setColor(0xff133444);
        density = getResources().getDisplayMetrics().density;
        setContentDescription("Campaign map. Tap a tile, drag to pan, pinch or double tap to zoom.");
        setClickable(true);
        gestures = new GestureDetector(context, new GestureDetector.SimpleOnGestureListener() {
            @Override public boolean onDown(MotionEvent e) { return true; }

            @Override public boolean onSingleTapConfirmed(MotionEvent e) {
                if (multiple || !isShown()) return false;
                pendingTap = pick(e.getX(), e.getY());
                return pendingTap >= 0 && performClick();
            }

            @Override public boolean onDoubleTap(MotionEvent e) {
                if (multiple) return true;
                int tile = pick(e.getX(), e.getY());
                if (tile >= 0 && radius < normal() * .5f) focus(tile);
                else scaleAt(2f, e.getX(), e.getY(), e.getX(), e.getY());
                return true;
            }

            @Override public boolean onScroll(MotionEvent down, MotionEvent move, float dx, float dy) {
                if (!multiple && radius > 0) {
                    cx += dx / radius;
                    cy += dy / radius;
                    constrain();
                }
                return true;
            }
        });
        gestures.setIsLongpressEnabled(false);
        pinch = new ScaleGestureDetector(context, new ScaleGestureDetector.SimpleOnScaleGestureListener() {
            float x, y;

            @Override public boolean onScaleBegin(ScaleGestureDetector detector) {
                x = detector.getFocusX();
                y = detector.getFocusY();
                return true;
            }

            @Override public boolean onScale(ScaleGestureDetector detector) {
                float u = detector.getFocusX(), v = detector.getFocusY();
                scaleAt(detector.getScaleFactor(), x, y, u, v);
                x = u;
                y = v;
                return true;
            }
        });
        pinch.setQuickScaleEnabled(false);
    }

    void bind(JSONObject state, int selected) {
        this.selected = selected;
        int width = state.optInt("cols", 0), height = state.optInt("rows", 0);
        boolean resized = cols != width || rows != height;
        cols = width;
        rows = height;
        if (resized) outlineWorld();
        JSONArray tiles = state.optJSONArray("tiles");
        if (bound != tiles || resized) {
            Arrays.fill(cells, null);
            bound = tiles;
            if (tiles != null) {
                for (int n = 0; n < tiles.length(); ++n) {
                    JSONObject tile = tiles.optJSONObject(n);
                    if (tile == null) continue;
                    int i = tile.optInt("i", -1);
                    if (inside(i)) cells[i] = new Cell(tile);
                }
                for (int y = 0; y < rows; ++y)
                    for (int x = 0; x < cols; ++x)
                        edges(x, y);
            }
        }
        if (resized || radius == 0) {
            int initial = inside(selected) ? selected : state.optInt("capital", -1);
            if (inside(initial)) focus(initial);
            else overview();
        }
        invalidate();
    }

    private boolean inside(int i) {
        return i >= 0 && i < cells.length && i % STRIDE < cols && i / STRIDE < rows;
    }

    private int index(int x, int y) {
        if (y < 0 || y >= rows) return -1;
        if (wraps()) x = Math.floorMod(x, cols);
        return x >= 0 && x < cols ? y * STRIDE + x : -1;
    }

    // Clockwise starting at the northeast edge. Only visible roads can form links.
    private void edges(int x, int y) {
        Cell t = cells[index(x, y)];
        if (t == null) return;
        for (int e = 0; e < 6; ++e) {
            int i = index(x + DX[e] + (DY[e] == 0 ? 0 : y & 1), y + DY[e]);
            Cell n = i < 0 ? null : cells[i];
            int bit = 1 << e;
            if (t.owner >= 0 && (n == null || n.owner != t.owner)) {
                t.border |= bit;
                if (n != null && n.owner >= 0) t.disputed |= bit;
            }
            if (n == null) continue;
            if (t.terrain == 6 && n.terrain != 6) t.shores |= bit;
            if ((t.road && (n.road || n.pop > 0)) || (t.pop > 0 && n.road)) t.links |= bit;
        }
    }

    private boolean wraps() { return cols >= 72; }

    // At atlas scale a single silhouette replaces up to 5,856 fog polygons.
    private void outlineWorld() {
        outline.rewind();
        if (cols <= 0 || rows <= 0) return;
        outline.moveTo(-STEP*.5f,-.5f);
        for (int x = 0; x < cols; ++x) {
            outline.lineTo(STEP*x,-1);
            outline.lineTo(STEP*(x+.5f),-.5f);
        }
        for (int y = 0; y < rows; ++y) {
            float x = STEP * (cols - .5f + .5f * (y&1));
            outline.lineTo(x,y*ROW-.5f);
            outline.lineTo(x,y*ROW+.5f);
        }
        float bottom = ROW*(rows-1);
        for (int x = cols-1; x >= 0; --x) {
            float center = STEP * (x + .5f * ((rows-1)&1));
            outline.lineTo(center,bottom+1);
            outline.lineTo(center-STEP*.5f,bottom+.5f);
        }
        for (int y = rows-1; y >= 0; --y) {
            float x = STEP * (-.5f + .5f * (y&1));
            outline.lineTo(x,y*ROW+.5f);
            outline.lineTo(x,y*ROW-.5f);
        }
        outline.close();
    }

    private float widthWorld() { return STEP * (cols + .5f); }
    private float heightWorld() { return ROW * rows + .5f; }
    private float middleX() { return STEP * (cols - .5f) * .5f; }
    private float middleY() { return ROW * (rows - 1) * .5f; }
    private float fit() {
        return Math.min(getWidth() / widthWorld(), getHeight() / heightWorld()) * .985f;
    }
    private float normal() {
        return Math.max(34 * density, Math.min(65 * density, Math.min(getWidth(), getHeight()) / 5.9f));
    }
    private static float clamp(float v, float lo, float hi) {
        return Math.max(lo, Math.min(v, hi));
    }

    void focus(int i) {
        if (!inside(i)) return;
        fitted = false;
        if (getWidth() == 0 || getHeight() == 0) {
            pendingFocus = i;
            return;
        }
        pendingFocus = -1;
        radius = Math.max(radius, normal());
        cx = STEP * (i % STRIDE + .5f * (i / STRIDE & 1));
        cy = ROW * (i / STRIDE);
        constrain();
    }

    void overview() {
        pendingFocus = -1;
        fitted = true;
        radius = fit();
        cx = middleX();
        cy = middleY();
        invalidate();
    }

    void zoom(float factor) {
        float x = getWidth() * .5f, y = getHeight() * .5f;
        scaleAt(factor, x, y, x, y);
    }

    private void scaleAt(float factor, float x, float y, float u, float v) {
        if (radius <= 0 || !Float.isFinite(factor) || factor <= 0) return;
        float next = clamp(radius * factor, fit(), Math.max(158 * density, fit()));
        float midX = .5f * getWidth(), midY = .5f * getHeight();
        // The same world position under (x,y) must stay under (u,v).
        cx += (x - midX) / radius - (u - midX) / next;
        cy += (y - midY) / radius - (v - midY) / next;
        radius = next;
        fitted = radius <= fit();
        constrain();
    }

    private void constrain() {
        if (radius <= 0 || cols < 1 || rows < 1) return;
        float span = getWidth() / radius;
        if (span >= widthWorld()) cx = middleX();
        else if (wraps()) {
            float period = cols * STEP;
            cx -= (float) Math.floor(cx / period) * period;
        } else {
            // A small margin keeps edge hexes accessible without losing the map.
            float limit = Math.min(widthWorld() * .5f, (widthWorld() - span) * .55f);
            cx = clamp(cx, middleX() - limit, middleX() + limit);
        }
        float vertical = Math.max(0, (heightWorld() - getHeight() / radius) * .55f);
        vertical = Math.min(vertical, heightWorld() * .5f);
        cy = clamp(cy, middleY() - vertical, middleY() + vertical);
        invalidate();
    }

    @Override protected void onSizeChanged(int w, int h, int oldW, int oldH) {
        super.onSizeChanged(w, h, oldW, oldH);
        if (cols <= 0 || rows <= 0) return;
        if (pendingFocus >= 0) focus(pendingFocus);
        else if (fitted) overview();
        else {
            radius = Math.max(fit(), radius);
            constrain();
        }
    }

    // SingleTapConfirmed dispatches performClick after double taps and pinches are ruled out.
    @android.annotation.SuppressLint("ClickableViewAccessibility")
    @Override public boolean onTouchEvent(MotionEvent event) {
        if (event.getActionMasked() == MotionEvent.ACTION_DOWN) {
            multiple = false;
            if (getParent() != null) getParent().requestDisallowInterceptTouchEvent(true);
        }
        if (event.getPointerCount() > 1) multiple = true;
        pinch.onTouchEvent(event);
        gestures.onTouchEvent(event);
        return true;
    }

    @Override public boolean performClick() {
        int i = pendingTap >= 0 ? pendingTap : selected;
        pendingTap = -1;
        if (!inside(i)) return false;
        super.performClick();
        tap.accept(i);
        return true;
    }

    private boolean repeat() { return wraps() && getWidth() < radius * widthWorld(); }

    // Hexes are Voronoi cells of the staggered lattice. Check the nearest
    // center of each nearby row, rejecting the sloped outer boundary.
    int pick(float x, float y) {
        if (radius <= 0) return -1;
        float wx = cx + (x - .5f * getWidth()) / radius;
        float wy = cy + (y - .5f * getHeight()) / radius;
        int row = Math.round(wy / ROW), best = -1;
        float distance = Float.MAX_VALUE;
        for (int r = Math.max(0, row - 1); r <= Math.min(rows - 1, row + 1); ++r) {
            float offset = (r & 1) * .5f;
            int col = Math.round(wx / STEP - offset);
            if (!repeat() && (col < 0 || col >= cols)) continue;
            float dx = Math.abs(wx - (col + offset) * STEP), dy = Math.abs(wy - r * ROW);
            if (dx > STEP * .5f || dy + dx / STEP > 1f) continue;
            float d = dx * dx + dy * dy;
            if (d < distance) { best = index(col, r); distance = d; }
        }
        return best;
    }

    @Override protected void onDraw(Canvas canvas) {
        canvas.drawColor(0xff081922);
        if (radius <= 0 || rows == 0 || cols == 0) return;
        final float ox = getWidth() * .5f - radius * cx, oy = getHeight() * .5f - radius * cy;
        final float step = radius * STEP;
        int start = Math.max(0, (int) Math.ceil((-oy - radius) / (ROW * radius)));
        int end = Math.min(rows - 1, (int) Math.floor((getHeight() - oy + radius) / (ROW * radius)));
        boolean repeat = repeat();
        boolean distant = radius < 10 * density;
        if (distant) {
            canvas.save();
            canvas.translate(ox,oy);
            canvas.scale(radius,radius);
            canvas.drawPath(outline,fog);
            if (repeat) {
                canvas.translate(-cols*STEP,0);
                canvas.drawPath(outline,fog);
                canvas.translate(2*cols*STEP,0);
                canvas.drawPath(outline,fog);
            }
            canvas.restore();
        }
        art.begin(canvas, radius, density);
        // Terrain before markers keeps border strokes and labels clear at any zoom.
        for (int pass = 0; pass < 2; ++pass) {
            for (int r = start; r <= end; ++r) {
                float base = ox + (r & 1) * step * .5f;
                int left = (int) Math.ceil(-base / step - .5f);
                int right = (int) Math.floor((getWidth() - base) / step + .5f);
                if (!repeat) { left = Math.max(0, left); right = Math.min(cols - 1, right); }
                for (int col = left; col <= right; ++col) {
                    int id = index(col, r);
                    Cell cell = cells[id];
                    if (cell == null && (pass == 0 ? distant : id != selected)) continue;
                    art.place(base + col * step, oy + ROW * radius * r);
                    if (pass == 0) art.terrain(cell, id);
                    else art.markers(cell, id == selected);
                }
            }
        }
        art.finish();
    }
}
