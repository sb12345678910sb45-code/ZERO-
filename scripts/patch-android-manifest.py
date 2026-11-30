#!/usr/bin/env python3
import sys,xml.etree.ElementTree as ET
p=sys.argv[1];ET.register_namespace("android","http://schemas.android.com/apk/res/android")
A="{http://schemas.android.com/apk/res/android}";parser=ET.XMLParser(target=ET.TreeBuilder(insert_comments=True));t=ET.parse(p,parser=parser);r=t.getroot()
perm="android.permission.REQUEST_INSTALL_PACKAGES"
overlay_perm="android.permission.SYSTEM_ALERT_WINDOW"
if not any(x.tag=="uses-permission" and x.get(A+"name")==perm for x in r):ET.SubElement(r,"uses-permission",{A+"name":perm})
if not any(x.tag=="uses-permission" and x.get(A+"name")==overlay_perm for x in r):ET.SubElement(r,"uses-permission",{A+"name":overlay_perm})
app=r.find("application")
if app is None:raise SystemExit("Qt manifest missing application")
if not any(x.tag=="activity" and x.get(A+"name")=="com.zero.toolbox.ApkInstallerActivity" for x in app):ET.SubElement(app,"activity",{A+"name":"com.zero.toolbox.ApkInstallerActivity",A+"exported":"false",A+"theme":"@android:style/Theme.Translucent.NoTitleBar"})
if not any(x.tag=="receiver" and x.get(A+"name")=="com.zero.toolbox.InstallStatusReceiver" for x in app):ET.SubElement(app,"receiver",{A+"name":"com.zero.toolbox.InstallStatusReceiver",A+"exported":"false"})
t.write(p,encoding="utf-8",xml_declaration=True)
