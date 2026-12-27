package com.davi.fexemu;
import android.app.Activity;
import android.os.Bundle;
import android.widget.ScrollView;
import android.widget.TextView;
public final class MainActivity extends Activity {
 static { System.loadLibrary("fexemu"); }
 private static native String nativeGetDiagnostics();
 @Override public void onCreate(Bundle state) {
  super.onCreate(state);
  TextView t=new TextView(this);
  t.setText("FEX-EMU-ANDROID\n\n"+nativeGetDiagnostics()+"\n\nEstrutura inicial: execução x86-64 ainda não implementada.");
  t.setTextSize(16); t.setPadding(32,32,32,32);
  ScrollView s=new ScrollView(this); s.addView(t); setContentView(s);
 }
}
