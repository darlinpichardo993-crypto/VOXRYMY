; VOXYMY installer - Inno Setup 6.3 or newer
; Build:  ISCC.exe /DAppVersion=0.0.1 /DStagingDir=C:\path\to\staging Installer\VOXYMY.iss
; StagingDir must contain the finished VOXYMY.vst3 bundle (folder).
; Output: build\installer\VOXYMY_Setup.exe

#ifndef AppVersion
  #define AppVersion "0.0.1"
#endif
#ifndef StagingDir
  #define StagingDir "..\build\staging"
#endif

#define AppName      "VOXYMY"
#define AppPublisher "YMY Audio Engineering"

[Setup]
AppId={{80C772A4-D420-4BED-AA08-37583BC40D6C}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
VersionInfoVersion={#AppVersion}
; The "application directory" is the system VST3 folder: C:\Program Files\Common Files\VST3
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
UsePreviousAppDir=no
DisableProgramGroupPage=yes
DisableReadyPage=no
; Keep the uninstaller out of the VST3 folder.
UninstallFilesDir={commonpf64}\{#AppPublisher}\{#AppName}
UninstallDisplayName={#AppName} {#AppVersion}
UninstallDisplayIcon={commonpf64}\{#AppPublisher}\{#AppName}\unins000.exe
OutputDir=..\build\installer
OutputBaseFilename=VOXYMY_Setup
SetupIconFile=..\Resources\Branding\icon.ico
WizardImageFile=..\Resources\Branding\installer_wizard.bmp
WizardSmallImageFile=..\Resources\Branding\installer_small.bmp
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
MinVersion=10.0

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Files]
; The .vst3 bundle -> C:\Program Files\Common Files\VST3\VOXYMY.vst3\...
Source: "{#StagingDir}\VOXYMY.vst3\*"; DestDir: "{commoncf64}\VST3\VOXYMY.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
; Stage 8 will add the factory presets and the PDF manual here.

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\VOXYMY.vst3"

[Messages]
FinishedLabel=VOXYMY was installed to the system VST3 folder. Rescan your plugins in FL Studio (Options > Manage plugins > Find installed plugins).
