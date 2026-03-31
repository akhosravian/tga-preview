// build_msi.js - Creates TgaPreview.msi using Windows Installer COM automation
//
// Usage: cscript //nologo installer\build_msi.js <path-to-dll> [output.msi]
//
// No external dependencies — uses only built-in Windows components:
//   - WindowsInstaller.Installer COM object
//   - makecab.exe
//   - Scripting.FileSystemObject

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------

var msiOpenDatabaseModeCreate  = 3;
var msiViewModifyInsert        = 1;
var msiViewModifyAssign        = 3;

// Summary Information property IDs
var PID_CODEPAGE   = 1;
var PID_TITLE      = 2;
var PID_SUBJECT    = 3;
var PID_AUTHOR     = 4;
var PID_KEYWORDS   = 5;
var PID_COMMENTS   = 6;
var PID_TEMPLATE   = 7;
var PID_REVNUMBER  = 9;
var PID_PAGECOUNT  = 14;
var PID_WORDCOUNT  = 15;

// Registry root values
var HKCR = 0;

// Component attributes
var msidbComponentAttributes64bit = 256;

// Stable GUIDs (do not change across versions)
var UPGRADE_CODE  = "{CF293DE7-E695-4FF1-8B09-F33959C7C695}";
var COMPONENT_ID  = "{B8328476-E4D0-482E-B83F-2687659DD750}";

// Our COM object CLSID and the system IThumbnailProvider handler GUID
var CLSID         = "{50A9A50C-CB74-4FA0-A346-0EEB73DAD9E4}";
var THUMB_HANDLER = "{E357FCCD-A995-4576-B01F-234630154E96}";

var PRODUCT_NAME    = "TGA Thumbnail Preview";
var PRODUCT_VERSION = "1.0.1";
var MANUFACTURER    = "tga-preview";

// ---------------------------------------------------------------------------
// Parse arguments
// ---------------------------------------------------------------------------

var args = WScript.Arguments;
if (args.length < 1) {
    WScript.Echo("Usage: cscript //nologo build_msi.js <path-to-dll> [output.msi]");
    WScript.Quit(1);
}

var dllPath = args(0);
var msiPath = args.length > 1 ? args(1) : "TgaPreview.msi";

var fso   = new ActiveXObject("Scripting.FileSystemObject");
var shell = new ActiveXObject("WScript.Shell");

dllPath = fso.GetAbsolutePathName(dllPath);
msiPath = fso.GetAbsolutePathName(msiPath);

if (!fso.FileExists(dllPath)) {
    WScript.Echo("ERROR: DLL not found: " + dllPath);
    WScript.Quit(1);
}

var dllSize = fso.GetFile(dllPath).Size;
var dllName = fso.GetFileName(dllPath);

// ---------------------------------------------------------------------------
// Generate a fresh ProductCode (changes every build)
// ---------------------------------------------------------------------------

var typelib = new ActiveXObject("Scriptlet.TypeLib");
var productCode = typelib.GUID.substr(0, 38).toUpperCase();
var packageCode = new ActiveXObject("Scriptlet.TypeLib").GUID.substr(0, 38).toUpperCase();

// ---------------------------------------------------------------------------
// Create cabinet
// ---------------------------------------------------------------------------

var cabPath = fso.GetParentFolderName(msiPath) + "\\cab1.cab";
var ddfPath = fso.GetParentFolderName(msiPath) + "\\_cab.ddf";

// Write DDF file for makecab
var ddf = fso.CreateTextFile(ddfPath, true);
ddf.WriteLine(".OPTION EXPLICIT");
ddf.WriteLine(".Set CabinetNameTemplate=cab1.cab");
ddf.WriteLine(".Set DiskDirectoryTemplate=" + fso.GetParentFolderName(msiPath));
ddf.WriteLine(".Set CompressionType=LZX");
ddf.WriteLine(".Set Cabinet=on");
ddf.WriteLine(".Set Compress=on");
ddf.WriteLine(".Set MaxDiskSize=0");
ddf.WriteLine("\"" + dllPath + "\" " + dllName);
ddf.Close();

var rc = shell.Run("makecab /F \"" + ddfPath + "\" /V1", 0, true);
if (rc !== 0) {
    WScript.Echo("ERROR: makecab failed with exit code " + rc);
    WScript.Quit(1);
}

// Clean up DDF and makecab temp files
try { fso.DeleteFile(ddfPath); } catch(e) {}
try { fso.DeleteFile(fso.GetParentFolderName(msiPath) + "\\setup.inf"); } catch(e) {}
try { fso.DeleteFile(fso.GetParentFolderName(msiPath) + "\\setup.rpt"); } catch(e) {}

if (!fso.FileExists(cabPath)) {
    WScript.Echo("ERROR: Cabinet file not created");
    WScript.Quit(1);
}

// ---------------------------------------------------------------------------
// Create MSI database
// ---------------------------------------------------------------------------

var installer = new ActiveXObject("WindowsInstaller.Installer");

// Delete existing MSI if present
if (fso.FileExists(msiPath)) fso.DeleteFile(msiPath);

var db = installer.OpenDatabase(msiPath, msiOpenDatabaseModeCreate);

// Helper: execute SQL with no return
function sql(query) {
    var view = db.OpenView(query);
    view.Execute();
    view.Close();
}

// ---------------------------------------------------------------------------
// Create tables
// ---------------------------------------------------------------------------

sql("CREATE TABLE `Property` (" +
    "`Property` CHAR(72) NOT NULL, " +
    "`Value` LONGCHAR NOT NULL LOCALIZABLE " +
    "PRIMARY KEY `Property`)");

sql("CREATE TABLE `Directory` (" +
    "`Directory` CHAR(72) NOT NULL, " +
    "`Directory_Parent` CHAR(72), " +
    "`DefaultDir` LONGCHAR NOT NULL LOCALIZABLE " +
    "PRIMARY KEY `Directory`)");

sql("CREATE TABLE `Component` (" +
    "`Component` CHAR(72) NOT NULL, " +
    "`ComponentId` CHAR(38), " +
    "`Directory_` CHAR(72) NOT NULL, " +
    "`Attributes` SHORT NOT NULL, " +
    "`Condition` CHAR(255), " +
    "`KeyPath` CHAR(72) " +
    "PRIMARY KEY `Component`)");

sql("CREATE TABLE `File` (" +
    "`File` CHAR(72) NOT NULL, " +
    "`Component_` CHAR(72) NOT NULL, " +
    "`FileName` CHAR(255) NOT NULL LOCALIZABLE, " +
    "`FileSize` LONG NOT NULL, " +
    "`Version` CHAR(72), " +
    "`Language` CHAR(20), " +
    "`Attributes` SHORT, " +
    "`Sequence` SHORT NOT NULL " +
    "PRIMARY KEY `File`)");

sql("CREATE TABLE `Registry` (" +
    "`Registry` CHAR(72) NOT NULL, " +
    "`Root` SHORT NOT NULL, " +
    "`Key` CHAR(255) NOT NULL LOCALIZABLE, " +
    "`Name` CHAR(255) LOCALIZABLE, " +
    "`Value` LONGCHAR LOCALIZABLE, " +
    "`Component_` CHAR(72) NOT NULL " +
    "PRIMARY KEY `Registry`)");

sql("CREATE TABLE `Feature` (" +
    "`Feature` CHAR(38) NOT NULL, " +
    "`Feature_Parent` CHAR(38), " +
    "`Title` CHAR(64) LOCALIZABLE, " +
    "`Description` CHAR(255) LOCALIZABLE, " +
    "`Display` SHORT, " +
    "`Level` SHORT NOT NULL, " +
    "`Directory_` CHAR(72), " +
    "`Attributes` SHORT NOT NULL " +
    "PRIMARY KEY `Feature`)");

sql("CREATE TABLE `FeatureComponents` (" +
    "`Feature_` CHAR(38) NOT NULL, " +
    "`Component_` CHAR(72) NOT NULL " +
    "PRIMARY KEY `Feature_`, `Component_`)");

sql("CREATE TABLE `Media` (" +
    "`DiskId` SHORT NOT NULL, " +
    "`LastSequence` SHORT NOT NULL, " +
    "`DiskPrompt` CHAR(64) LOCALIZABLE, " +
    "`Cabinet` CHAR(255), " +
    "`VolumeLabel` CHAR(32), " +
    "`Source` CHAR(72) " +
    "PRIMARY KEY `DiskId`)");

sql("CREATE TABLE `LaunchCondition` (" +
    "`Condition` CHAR(255) NOT NULL, " +
    "`Description` CHAR(255) NOT NULL LOCALIZABLE " +
    "PRIMARY KEY `Condition`)");

sql("CREATE TABLE `InstallExecuteSequence` (" +
    "`Action` CHAR(72) NOT NULL, " +
    "`Condition` CHAR(255), " +
    "`Sequence` SHORT " +
    "PRIMARY KEY `Action`)");

sql("CREATE TABLE `InstallUISequence` (" +
    "`Action` CHAR(72) NOT NULL, " +
    "`Condition` CHAR(255), " +
    "`Sequence` SHORT " +
    "PRIMARY KEY `Action`)");

sql("CREATE TABLE `CustomAction` (" +
    "`Action` CHAR(72) NOT NULL, " +
    "`Type` SHORT NOT NULL, " +
    "`Source` CHAR(72), " +
    "`Target` CHAR(255) " +
    "PRIMARY KEY `Action`)");

sql("CREATE TABLE `Upgrade` (" +
    "`UpgradeCode` CHAR(38) NOT NULL, " +
    "`VersionMin` CHAR(20), " +
    "`VersionMax` CHAR(20), " +
    "`Language` CHAR(255), " +
    "`Attributes` LONG NOT NULL, " +
    "`Remove` CHAR(255), " +
    "`ActionProperty` CHAR(72) NOT NULL " +
    "PRIMARY KEY `UpgradeCode`, `VersionMin`, `VersionMax`, `Language`, `Attributes`)");

// ---------------------------------------------------------------------------
// Populate Property table
// ---------------------------------------------------------------------------

sql("INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductCode', '" + productCode + "')");
sql("INSERT INTO `Property` (`Property`, `Value`) VALUES ('UpgradeCode', '" + UPGRADE_CODE + "')");
sql("INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductName', '" + PRODUCT_NAME + "')");
sql("INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductVersion', '" + PRODUCT_VERSION + "')");
sql("INSERT INTO `Property` (`Property`, `Value`) VALUES ('Manufacturer', '" + MANUFACTURER + "')");
sql("INSERT INTO `Property` (`Property`, `Value`) VALUES ('ProductLanguage', '1033')");
sql("INSERT INTO `Property` (`Property`, `Value`) VALUES ('ALLUSERS', '1')");
sql("INSERT INTO `Property` (`Property`, `Value`) VALUES ('SecureCustomProperties', 'PREVIOUSVERSIONS')");

// ---------------------------------------------------------------------------
// Populate Upgrade table (major upgrade — removes any prior version)
// ---------------------------------------------------------------------------

// Detect any previously installed version with our UpgradeCode.
// Attributes 256 = msidbUpgradeAttributesVersionMinInclusive.
// VersionMax is empty so there is no upper bound — any old version is matched.
sql("INSERT INTO `Upgrade` (`UpgradeCode`, `VersionMin`, `VersionMax`, `Language`, `Attributes`, `Remove`, `ActionProperty`) " +
    "VALUES ('" + UPGRADE_CODE + "', '0.0.0', '', '', 256, '', 'PREVIOUSVERSIONS')");

// ---------------------------------------------------------------------------
// Populate Directory table
// ---------------------------------------------------------------------------

sql("INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('TARGETDIR', '', 'SourceDir')");
sql("INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('ProgramFiles64Folder', 'TARGETDIR', '.')");
sql("INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('INSTALLFOLDER', 'ProgramFiles64Folder', 'TgaPreview')");
sql("INSERT INTO `Directory` (`Directory`, `Directory_Parent`, `DefaultDir`) VALUES ('SystemFolder', 'TARGETDIR', '.')");

// ---------------------------------------------------------------------------
// Populate Component table (64-bit component, key path = DLL file)
// ---------------------------------------------------------------------------

sql("INSERT INTO `Component` (`Component`, `ComponentId`, `Directory_`, `Attributes`, `Condition`, `KeyPath`) " +
    "VALUES ('TgaDll', '" + COMPONENT_ID + "', 'INSTALLFOLDER', " + msidbComponentAttributes64bit + ", '', 'tga_thumbnail.dll')");

// ---------------------------------------------------------------------------
// Populate File table
// ---------------------------------------------------------------------------

sql("INSERT INTO `File` (`File`, `Component_`, `FileName`, `FileSize`, `Version`, `Language`, `Attributes`, `Sequence`) " +
    "VALUES ('tga_thumbnail.dll', 'TgaDll', 'tga_thumbnail.dll', " + dllSize + ", '', '', 0, 1)");

// ---------------------------------------------------------------------------
// Populate Registry table
// ---------------------------------------------------------------------------

// CLSID registration — default value = friendly name
sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegClsid', " + HKCR + ", 'CLSID\\" + CLSID + "', '', '" + PRODUCT_NAME + "', 'TgaDll')");

// InProcServer32 — default value = DLL path
sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegInproc', " + HKCR + ", 'CLSID\\" + CLSID + "\\InProcServer32', '', '[INSTALLFOLDER]tga_thumbnail.dll', 'TgaDll')");

// InProcServer32 — ThreadingModel
sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegThread', " + HKCR + ", 'CLSID\\" + CLSID + "\\InProcServer32', 'ThreadingModel', 'Apartment', 'TgaDll')");

// Create our ProgId with a thumbnail handler
sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegProgId', " + HKCR + ", 'TgaPreview.tga', '', 'TGA Image', 'TgaDll')");

sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegProgIdThumb', " + HKCR + ", 'TgaPreview.tga\\ShellEx\\" + THUMB_HANDLER + "', '', '" + CLSID + "', 'TgaDll')");

// Set PerceivedType=image on .tga
sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegPerceived', " + HKCR + ", '.tga', 'PerceivedType', 'image', 'TgaDll')");

// Add our ProgId to .tga\OpenWithProgids
sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegOpenWith', " + HKCR + ", '.tga\\OpenWithProgids', 'TgaPreview.tga', '', 'TgaDll')");

// .tga shell extension handler (direct on extension)
sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegShellEx', " + HKCR + ", '.tga\\ShellEx\\" + THUMB_HANDLER + "', '', '" + CLSID + "', 'TgaDll')");

// SystemFileAssociations
sql("INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) " +
    "VALUES ('RegSysAssoc', " + HKCR + ", 'SystemFileAssociations\\.tga\\ShellEx\\" + THUMB_HANDLER + "', '', '" + CLSID + "', 'TgaDll')");

// ---------------------------------------------------------------------------
// Populate CustomAction table (thumbnail cache clear + reboot prompt)
// ---------------------------------------------------------------------------

// Delete thumbnail cache so Explorer regenerates previews with the new handler.
sql("INSERT INTO `CustomAction` (`Action`, `Type`, `Source`, `Target`) " +
    "VALUES ('ClearThumbCache', 34, 'SystemFolder', " +
    "'cmd.exe /c del /f /q \"%LOCALAPPDATA%\\Microsoft\\Windows\\Explorer\\thumbcache_*.db\" 2>nul & exit /b 0')");

// Schedule a reboot prompt — MSI will ask the user to restart after install.
sql("INSERT INTO `CustomAction` (`Action`, `Type`, `Source`, `Target`) " +
    "VALUES ('SetReboot', 51, 'REBOOT', 'Force')");

// ---------------------------------------------------------------------------
// Populate Feature / FeatureComponents
// ---------------------------------------------------------------------------

sql("INSERT INTO `Feature` (`Feature`, `Feature_Parent`, `Title`, `Description`, `Display`, `Level`, `Directory_`, `Attributes`) " +
    "VALUES ('Main', '', '" + PRODUCT_NAME + "', 'TGA thumbnail handler for Windows Explorer', 1, 1, 'INSTALLFOLDER', 0)");

sql("INSERT INTO `FeatureComponents` (`Feature_`, `Component_`) VALUES ('Main', 'TgaDll')");

// ---------------------------------------------------------------------------
// Populate Media table (embedded cabinet)
// ---------------------------------------------------------------------------

sql("INSERT INTO `Media` (`DiskId`, `LastSequence`, `DiskPrompt`, `Cabinet`, `VolumeLabel`, `Source`) " +
    "VALUES (1, 1, '', '#cab1.cab', '', '')");

// ---------------------------------------------------------------------------
// Populate LaunchCondition (require 64-bit Windows)
// ---------------------------------------------------------------------------

sql("INSERT INTO `LaunchCondition` (`Condition`, `Description`) " +
    "VALUES ('VersionNT64', 'This installer requires 64-bit Windows.')");

// ---------------------------------------------------------------------------
// Populate InstallExecuteSequence
// ---------------------------------------------------------------------------

var execSeq = [
    ["LaunchConditions",        "",  100],
    ["FindRelatedProducts",     "",  200],
    ["CostInitialize",          "",  800],
    ["FileCost",                "",  900],
    ["CostFinalize",            "", 1000],
    ["InstallValidate",         "", 1400],
    ["SetReboot",               "", 1490],
    ["InstallInitialize",       "", 1500],
    ["RemoveExistingProducts",  "", 1550],
    ["ProcessComponents",       "", 1600],
    ["UnpublishFeatures",       "", 1800],
    ["RemoveRegistryValues",    "", 2600],
    ["RemoveFiles",             "", 3500],
    ["InstallFiles",            "", 4000],
    ["WriteRegistryValues",     "", 5000],
    ["RegisterProduct",         "", 6100],
    ["PublishFeatures",         "", 6300],
    ["PublishProduct",          "", 6400],
    ["InstallFinalize",         "", 6600],
    ["ClearThumbCache",         "", 6601],
    ["ScheduleReboot",          "", 6602]
];

for (var i = 0; i < execSeq.length; i++) {
    var a = execSeq[i];
    sql("INSERT INTO `InstallExecuteSequence` (`Action`, `Condition`, `Sequence`) " +
        "VALUES ('" + a[0] + "', '" + a[1] + "', " + a[2] + ")");
}

// ---------------------------------------------------------------------------
// Populate InstallUISequence (minimal — no custom UI)
// ---------------------------------------------------------------------------

var uiSeq = [
    ["LaunchConditions", "",  100],
    ["CostInitialize",  "",  800],
    ["FileCost",         "",  900],
    ["CostFinalize",     "", 1000],
    ["ExecuteAction",    "", 1300]
];

for (var i = 0; i < uiSeq.length; i++) {
    var a = uiSeq[i];
    sql("INSERT INTO `InstallUISequence` (`Action`, `Condition`, `Sequence`) " +
        "VALUES ('" + a[0] + "', '" + a[1] + "', " + a[2] + ")");
}

// ---------------------------------------------------------------------------
// Embed cabinet into _Streams table
// ---------------------------------------------------------------------------

var viewStreams = db.OpenView("SELECT `Name`, `Data` FROM `_Streams`");
viewStreams.Execute();

var rec = installer.CreateRecord(2);
rec.StringData(1) = "cab1.cab";
rec.SetStream(2, cabPath);
viewStreams.Modify(msiViewModifyAssign, rec);
viewStreams.Close();

// Clean up cabinet file
try { fso.DeleteFile(cabPath); } catch(e) {}

// ---------------------------------------------------------------------------
// Set Summary Information stream
// ---------------------------------------------------------------------------

var si = db.SummaryInformation(20);
si.Property(PID_CODEPAGE)  = 1252;
si.Property(PID_TITLE)     = "Installation Database";
si.Property(PID_SUBJECT)   = PRODUCT_NAME;
si.Property(PID_AUTHOR)    = MANUFACTURER;
si.Property(PID_KEYWORDS)  = "Installer";
si.Property(PID_COMMENTS)  = "TGA thumbnail handler for Windows Explorer";
si.Property(PID_TEMPLATE)  = "x64;1033";
si.Property(PID_REVNUMBER) = packageCode;
si.Property(PID_PAGECOUNT) = 200;     // Minimum Installer version 2.0
si.Property(PID_WORDCOUNT) = 2;       // Compressed, short file names
si.Persist();

// ---------------------------------------------------------------------------
// Commit and done
// ---------------------------------------------------------------------------

db.Commit();

WScript.Echo("Created " + msiPath + " (" + fso.GetFile(msiPath).Size + " bytes)");
WScript.Echo("  ProductCode: " + productCode);
WScript.Echo("  UpgradeCode: " + UPGRADE_CODE);
WScript.Echo("");
WScript.Echo("Install:   msiexec /i " + fso.GetFileName(msiPath));
WScript.Echo("Uninstall: msiexec /x " + fso.GetFileName(msiPath));
