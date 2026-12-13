; Defines which Suite applications and supporting files the Windows installer deploys.
[Setup]
AppId={{E2A9C4B1-7D3F-4B58-A6C2-91F0D5E8B3A7}
AppName=Ralvioli Suite
AppVersion=1.1.7
AppPublisher=Ralvioli
#ifdef XpSetup
DefaultDirName={pf}\Ralvioli Suite
#else
DefaultDirName={autopf}\Ralvioli Suite
#endif
DefaultGroupName=Ralvioli Suite
DisableProgramGroupPage=yes
OutputDir=build
#ifdef XpSetup
OutputBaseFilename=Ralvioli Suite XP x64 Setup
#else
#ifdef X86Setup
OutputBaseFilename=Ralvioli-Suite-x86-Setup
#else
OutputBaseFilename=Ralvioli-Suite-x64-Setup
#endif
#endif
SetupIconFile=RalvioliMerger.ico
UninstallDisplayIcon={uninstallexe}
Compression=lzma2
SolidCompression=yes
#ifdef XpSetup
MinVersion=0,5.2sp2
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
#else
WizardStyle=modern
#ifdef X86Setup
ArchitecturesAllowed=x86compatible
#else
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
#endif
#endif
PrivilegesRequired=admin

[Types]
Name: "full"; Description: "All applications"
Name: "custom"; Description: "Choose applications"; Flags: iscustom

[Components]
Name: "merger"; Description: "Ralvioli Merger"; Types: full custom
Name: "viewer"; Description: "Ralvioli Viewer"; Types: full custom
Name: "plotter"; Description: "Ralvioli Plotter"; Types: full custom

[Tasks]
Name: "desktopicons"; Description: "Create desktop shortcuts"; Flags: unchecked; Components: merger or viewer or plotter

Name: "algotexdriver"; Description: "Install the Algotex VEGA USB driver"; Flags: unchecked; Components: plotter

#ifdef XpSetup
#define AppBuildDir "build\xp-x64"
#define DesktopDir "{commondesktop}"
#else
#ifdef X86Setup
#define AppBuildDir "build\x86"
#else
#define AppBuildDir "build"
#endif
#define DesktopDir "{autodesktop}"
#endif

[Files]
Source: "{#AppBuildDir}\Ralvioli Merger.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: merger
Source: "{#AppBuildDir}\Ralvioli Viewer.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: viewer
Source: "{#AppBuildDir}\Ralvioli Plotter.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: plotter or merger
Source: "RalvioliPlotter.ini"; DestDir: "{app}"; DestName: "Ralvioli Plotter.ini"; Permissions: users-modify; Flags: onlyifdoesntexist uninsneveruninstall; Components: plotter or merger
#ifdef X86Setup
Source: "drivers\Algotex_USB_Plotter\libusbK-x86.dll"; DestDir: "{app}"; DestName: "libusbK.dll"; Flags: ignoreversion; Components: plotter or merger
#else
Source: "drivers\Algotex_USB_Plotter\libusbK.dll"; DestDir: "{app}"; Flags: ignoreversion; Components: plotter or merger
#endif
Source: "drivers\Algotex_USB_Plotter\InstallDriver.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall; Components: plotter; Tasks: algotexdriver

[Run]
; Run the supplied installer with its normal driver wizard and wait for it to finish.
Filename: "{tmp}\InstallDriver.exe"; StatusMsg: "Installing the Algotex VEGA USB driver..."; Flags: waituntilterminated; Components: plotter; Tasks: algotexdriver

[Icons]
Name: "{group}\Ralvioli Merger"; Filename: "{app}\Ralvioli Merger.exe"; Components: merger
Name: "{group}\Ralvioli Viewer"; Filename: "{app}\Ralvioli Viewer.exe"; Components: viewer
Name: "{group}\Ralvioli Plotter"; Filename: "{app}\Ralvioli Plotter.exe"; Components: plotter or merger
Name: "{group}\Uninstall Ralvioli Suite"; Filename: "{uninstallexe}"
Name: "{#DesktopDir}\Ralvioli Merger"; Filename: "{app}\Ralvioli Merger.exe"; Tasks: desktopicons; Components: merger
Name: "{#DesktopDir}\Ralvioli Viewer"; Filename: "{app}\Ralvioli Viewer.exe"; Tasks: desktopicons; Components: viewer
Name: "{#DesktopDir}\Ralvioli Plotter"; Filename: "{app}\Ralvioli Plotter.exe"; Tasks: desktopicons; Components: plotter or merger
