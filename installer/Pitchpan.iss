; Pitchpan - Windows installer (Inno Setup 6)
; Build:  ISCC.exe installer\Pitchpan.iss
; Output: build\installer\Pitchpan-<version>-Windows-Setup.exe

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef PluginDir
  #define PluginDir "..\build\Pitchpan_artefacts\Release\VST3\Pitchpan.vst3"
#endif

[Setup]
AppId={{8F3A2C61-4B7E-4D2A-9C5E-2B71D6A4E913}
AppName=Pitchpan
AppVersion={#AppVersion}
AppVerName=Pitchpan {#AppVersion}
AppPublisher=Pitchpan
DefaultDirName={autopf}\Pitchpan
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\build\installer
OutputBaseFilename=Pitchpan-{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=Pitchpan (VST3)
ShowLanguageDialog=auto

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "he"; MessagesFile: "compiler:Languages\Hebrew.isl"

[Messages]
en.FinishedLabel=Pitchpan is installed.%n%nOpen Ableton Live. If it doesn't show up under Plug-Ins, go to Options > Preferences > Plug-Ins, turn on "Use VST3 Plug-In System Folders" and click Rescan.
he.FinishedLabel=Pitchpan הותקן.%n%nפתחו את אבלטון. אם הוא לא מופיע תחת Plug-Ins, היכנסו ל־Options > Preferences > Plug-Ins, הדליקו את "Use VST3 Plug-In System Folders" ולחצו Rescan.

[Files]
; the plugin itself goes into the standard VST3 folder: C:\Program Files\Common Files\VST3
Source: "{#PluginDir}\*"; DestDir: "{commoncf64}\VST3\Pitchpan.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Pitchpan.vst3"
