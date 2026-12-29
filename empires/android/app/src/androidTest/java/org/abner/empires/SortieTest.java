package org.abner.empires;

/** Exercise the native encounter on the instrumentation thread without opening the campaign. */
final class SortieTest {
    private static final int LIMIT = 240 * 20;
    private static final int UNITS = 18, UNIT_STRIDE = 10, SHOT_STRIDE = 7;

    private static void require(boolean ok, String reason) {
        if (!ok) throw new AssertionError("Field battle: " + reason);
    }

    private static float[] frame(int steps) {
        float[] f = FieldBridge.frame(steps);
        require(f != null && f.length >= UNITS + 2, "missing frame header");
        for (float value : f) require(Float.isFinite(value), "non-finite frame value");
        require(f[3] == -1 || f[3] == 0 || f[3] == 1, "invalid winner");
        require(f[4] >= 35 && f[4] <= 100 && f[5] >= 0 && f[5] <= 65, "reserve violation");
        for (int i = 11; i < UNITS; i += 3) {
            require(f[i] == -1 || f[i] == 0 || f[i] == 1, "invalid post owner");
        }
        int units = (int) f[UNITS];
        require(units == f[UNITS] && units >= 0 && units <= (f.length - UNITS - 2) / UNIT_STRIDE,
                "invalid unit count");
        int shots = UNITS + 1 + units * UNIT_STRIDE;
        for (int i = UNITS + 1; i < shots; i += UNIT_STRIDE) {
            require(f[i+1] == 0 || f[i+1] == 1, "invalid team");
            require(f[i+7] >= 0 && f[i+7] <= 1, "invalid health");
            require(f[i+8] == 0 || f[i+8] == 1, "invalid selection flag");
            require(f[i+9] == 0 || f[i+9] == 1, "invalid mobility flag");
        }
        require(f[shots] >= 0 && f[shots] == (int) f[shots] &&
                f[shots] * SHOT_STRIDE == f.length - shots - 1, "invalid projectile buffer");
        return f;
    }

    private static float[] start(int seed, int terrain, int era) {
        String error = FieldBridge.start(seed, terrain, 25, 20, era);
        require("".equals(error), "could not start mission: " + error);
        float[] ground = FieldBridge.terrain();
        require(ground != null && ground.length >= 4 && ground[0] > 1 && ground[1] > 1 &&
                ground[0] * ground[1] == ground.length - 4, "invalid terrain grid");
        for (float value : ground) require(Float.isFinite(value), "non-finite terrain");
        float[] f = frame(0);
        require(f[0] == 0 && f[1] == 0 && f[2] == 0 && f[3] == -1 && f[4] == 100 &&
                f[5] == 0 && f[6] == 1 && f[UNITS] > 0, "initial wave or scores did not reset");
        return f;
    }

    private static double nearestFriendly(float[] f, boolean checkSelection) {
        double nearest = Double.POSITIVE_INFINITY;
        for (int n = 0, i = UNITS + 1; n < f[UNITS]; n++, i += UNIT_STRIDE) {
            if (f[i+1] != 0 || f[i+9] == 0) continue;
            if (checkSelection) require(f[i+8] == 1, "select all missed a friendly unit");
            nearest = Math.min(nearest, Math.hypot(f[i+3] - f[9], f[i+5] - f[10]));
        }
        require(Double.isFinite(nearest), "no friendly mobile units");
        return nearest;
    }

    static void run() {
        try {
            start(147, 2, 2);
            FieldBridge.order(0, 0, 0, 0);
            double initial = nearestFriendly(frame(0), true);
            FieldBridge.order(8, 0, 0, 0);
            float[] f = null;
            for (int n = 0; n < 6; n++) f = frame(16);
            require(f[0] == 96 && nearestFriendly(f, false) < initial, "no movement toward post A");

            FieldBridge.order(7, 0, 0, 0);
            while (f[0] < LIMIT && f[3] < 0) {
                float[] next = frame(16);
                require(next[0] > f[0] && next[0] <= f[0] + 16, "invalid tick advance");
                require(next[1] >= f[1] && next[2] >= f[2], "score went backwards");
                require(next[6] >= f[6] && next[6] <= 5, "invalid reinforcement wave");
                f = next;
            }
            require(f[3] >= 0 && f[0] <= LIMIT, "no resolution by the four-minute deadline");
            require(f[6] > 1 && f[1] + f[2] > 0, "no reinforcements or objective scoring");
            float[] done = frame(16);
            require(done[0] == f[0] && done[3] == f[3] && done[4] == f[4] && done[5] == f[5],
                    "terminal outcome changed");
        } finally {
            FieldBridge.close();
        }
        try {
            start(911, 5, 4);
            require(frame(16)[0] == 16, "restarted simulation did not advance");
        } finally {
            FieldBridge.close();
        }
    }
}
