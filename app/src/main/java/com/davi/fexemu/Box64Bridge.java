package com.davi.fexemu;
/** Interface JNI reservada. A inicialização do runtime permanece desativada. */
public final class Box64Bridge {
 private Box64Bridge() {}
 public static native String getRuntimeStatus();
}
