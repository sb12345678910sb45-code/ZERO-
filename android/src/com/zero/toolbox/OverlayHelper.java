package com.zero.toolbox;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.graphics.PixelFormat;
import android.graphics.Color;
import android.graphics.Point;
import android.net.Uri;
import android.provider.Settings;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.TextView;
import android.widget.Toast;

public final class OverlayHelper {
 private static View view;
 private static WindowManager manager;
 public static void toggle(Activity activity) {
  if(!Settings.canDrawOverlays(activity)){
   Intent i=new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,Uri.parse("package:"+activity.getPackageName()));
   activity.startActivity(i);
   Toast.makeText(activity,"请允许 ZERO 显示在其他应用上层，然后再次点击浮窗按钮",Toast.LENGTH_LONG).show();
   return;
  }
  if(view!=null){try{manager.removeView(view);}catch(Exception ignored){}view=null;manager=null;return;}
  Context app=activity.getApplicationContext();
  manager=(WindowManager)app.getSystemService(Context.WINDOW_SERVICE);
  TextView panel=new TextView(app);
  panel.setText("ZERO 浮窗\\n拖动移动 · 点击关闭");
  panel.setTextColor(Color.WHITE);
  panel.setTextSize(14);
  panel.setPadding(22,16,22,16);
  panel.setBackgroundColor(0xEE18304A);
  final WindowManager.LayoutParams lp=new WindowManager.LayoutParams(
    WindowManager.LayoutParams.WRAP_CONTENT,WindowManager.LayoutParams.WRAP_CONTENT,
    WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
    WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE|WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
    PixelFormat.TRANSLUCENT);
  lp.gravity=Gravity.TOP|Gravity.START;lp.x=32;lp.y=180;
  final int[] start={0,0};final float[] touch={0,0};final boolean[] moved={false};
  panel.setOnTouchListener((v,e)->{
   if(e.getAction()==MotionEvent.ACTION_DOWN){start[0]=lp.x;start[1]=lp.y;touch[0]=e.getRawX();touch[1]=e.getRawY();moved[0]=false;return true;}
   if(e.getAction()==MotionEvent.ACTION_MOVE){int dx=(int)(e.getRawX()-touch[0]),dy=(int)(e.getRawY()-touch[1]);if(Math.abs(dx)+Math.abs(dy)>8)moved[0]=true;lp.x=start[0]+dx;lp.y=start[1]+dy;try{manager.updateViewLayout(view,lp);}catch(Exception ignored){}return true;}
   if(e.getAction()==MotionEvent.ACTION_UP){if(!moved[0]){try{manager.removeView(view);}catch(Exception ignored){}view=null;manager=null;}return true;}
   return true;
  });
  view=panel;
  try{manager.addView(view,lp);}catch(Exception e){view=null;manager=null;Toast.makeText(activity,"浮窗创建失败："+e.getMessage(),Toast.LENGTH_LONG).show();}
 }
}
