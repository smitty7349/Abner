package org.abner.empires;

/** One in-memory sortie. Campaign changes are committed separately after resolution. */
final class FieldBridge {
    static { System.loadLibrary("empires"); }
    static synchronized native String start(int seed, int terrain, int attack, int defense, int era);
    static synchronized native float[] terrain();
    static synchronized native float[] frame(int steps);
    static synchronized native void order(int op, int id, float x, float z);
    static synchronized native void close();
}
