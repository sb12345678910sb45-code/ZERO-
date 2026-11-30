package com.zero.toolbox;
import android.content.*;import android.content.pm.PackageInstaller;import android.widget.Toast;
public final class InstallStatusReceiver extends BroadcastReceiver {
 @Override public void onReceive(Context c,Intent i){int s=i.getIntExtra(PackageInstaller.EXTRA_STATUS,PackageInstaller.STATUS_FAILURE);if(s==PackageInstaller.STATUS_PENDING_USER_ACTION){Intent confirm=i.getParcelableExtra(Intent.EXTRA_INTENT);if(confirm!=null){confirm.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);c.startActivity(confirm);}}else if(s==PackageInstaller.STATUS_SUCCESS)Toast.makeText(c,"APK 安装成功",Toast.LENGTH_LONG).show();else Toast.makeText(c,"APK 安装失败："+s+" "+i.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE),Toast.LENGTH_LONG).show();}
}