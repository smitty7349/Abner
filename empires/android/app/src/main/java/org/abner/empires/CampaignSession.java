package org.abner.empires;

import android.content.Context;
import android.os.Handler;
import android.os.Looper;
import org.json.JSONException;
import org.json.JSONObject;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.Executor;
import java.util.concurrent.Executors;
import java.util.function.Consumer;

/** A single campaign thread also orders saves across Activity recreation. */
final class CampaignSession {
    static { System.loadLibrary("empires"); }
    private static final Executor worker = Executors.newSingleThreadExecutor(
        r -> new Thread(null, r, "Campaign", 8L * 1024 * 1024));
    private static native byte[] call(String op, int a, int b, int c, int d, int e, String file);
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final File save;
    private boolean closed;

    CampaignSession(Context context) {
        save = new File(context.getFilesDir(), "campaign-v14.sav");
    }
    boolean hasSave() { return save.isFile(); }
    void close() { closed = true; }

    static final class Order {
        final String op;
        final int a, b, c, d, e;
        Order(String name, int param) { this(name,param,0,0,0,0); }
        Order(String name, int a, int b, int c, int d, int e) {
            op=name; this.a=a; this.b=b; this.c=c; this.d=d; this.e=e;
        }
        Order(JSONObject item) {
            this(item.optString("op"), item.optInt("a"), item.optInt("b"), item.optInt("c"),
                 item.optInt("d"), item.optInt("e"));
        }
        Order targeting(int tile) { return new Order(op,a,tile,c,d,e); }
        Order confirmed() { return new Order(op,a,b,c,d,1); }
    }
    static final class Result {
        JSONObject response, state;
        String error="", warning="";
    }
    private JSONObject query(Order order) throws JSONException {
        byte[] data=call(order.op,order.a,order.b,order.c,order.d,order.e,save.getAbsolutePath());
        return new JSONObject(new String(data, StandardCharsets.UTF_8));
    }
    // Finish each committed order on disk before showing the next decision.
    void submit(Order order, boolean refresh, Consumer<Result> next) {
        worker.execute(() -> {
            Result result = new Result();
            try {
                result.response = query(order);
                result.error = result.response.optString("error");
                if (refresh && result.error.isEmpty() && !result.response.has("confirm")) {
                    if (!order.op.equals("resume") && !order.op.equals("new")) {
                        result.warning = query(new Order("save",0)).optString("error");
                    }
                    result.state = query(new Order("state",0));
                    result.error = result.state.optString("error");
                }
            } catch (JSONException | RuntimeException ex) {
                result.error = "Cannot read this campaign. Return to the title and try Continue.";
                android.util.Log.e("Empires", "Campaign response failed", ex);
            }
            ui.post(() -> { if (!closed) next.accept(result); });
        });
    }
}
