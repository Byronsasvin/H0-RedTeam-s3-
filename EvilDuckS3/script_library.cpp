#include "script_library.h"
#include "storage.h"
#include "spiffs.h"
#include <SPIFFS.h>

struct ExampleScript {
  const char *name;
  const char *body;
};

static const ExampleScript EXAMPLES[] = {
  {"examples/hello.txt",
   "REM EvilDuck example — types Hello World in notepad (Windows)\n"
   "DEFAULTDELAY 100\n"
   "GUI r\n"
   "DELAY 500\n"
   "STRING notepad\n"
   "ENTER\n"
   "DELAY 500\n"
   "STRING Hello from EvilDuck!\n"},
  {"examples/linux_shell.txt",
   "REM Open terminal on many Linux desktops\n"
   "DEFAULTDELAY 100\n"
   "GUI\n"
   "DELAY 300\n"
   "STRING terminal\n"
   "ENTER\n"
   "DELAY 500\n"
   "STRING echo EvilDuck was here\n"
   "ENTER\n"},
  {"examples/save_log.txt",
   "REM Device file I/O example (writes to SD)\n"
   "VAR $msg = captured\n"
   "SAVE sd:loot.txt STRING $msg\n"
   "APPEND sd:loot.txt STRING \\nmore data\n"},
  {"examples/attackmode_demo.txt",
   "REM Toggle USB modes (HID + storage)\n"
   "ATTACKMODE HID STORAGE\n"
   "DELAY 1000\n"
   "STRING storage and keyboard active\n"},
  {"windows/hacker_terminals_3_monitors.txt",
   "REM Windows - open three hacker terminal graphics on each monitor\n"
   "DEFAULTDELAY 50\n"
   "GUI r\n"
   "DELAY 450\n"
   "STRING cmd /k C:\\Users\\CiferTech\\Desktop\\EvilDuckS3\\scripts\\windows\\run_hacker_terminals.cmd\n"
   "ENTER\n"},
  {"demos/09_wifi_demo_visual_only.txt",
   "REM DEMO VISUAL ONLY - no real command is executed.\n"
   "REM Lab/training use only, on your own test machine.\n"
   "REM\n"
   "REM Opens Notepad and types a FAKE transcript that looks like the\n"
   "REM output of a WiFi credential dump (netsh wlan show profile\n"
   "REM key=clear). Nothing is read from the real system, nothing is\n"
   "REM saved or copied anywhere - it only exists in this Notepad\n"
   "REM window until you close it without saving.\n"
   "DEFAULTDELAY 80\n"
   "DELAY 500\n"
   "GUI r\n"
   "DELAY 400\n"
   "STRING notepad\n"
   "ENTER\n"
   "DELAY 600\n"
   "STRING C:\\Users\\demo> netsh wlan show profile name=\"Example-Lab-WiFi\" key=clear\n"
   "ENTER\n"
   "STRING [This is a simulated transcript for a security awareness demo.]\n"
   "ENTER\n"
   "STRING [No real command ran. No real network or password is shown.]\n"
   "ENTER\n"
   "ENTER\n"
   "STRING Profile Example-Lab-WiFi\n"
   "ENTER\n"
   "STRING =======================\n"
   "ENTER\n"
   "STRING     Authentication         : WPA2-Personal\n"
   "ENTER\n"
   "STRING     Cipher                 : CCMP\n"
   "ENTER\n"
   "STRING     Security key           : ThisIsNotARealPassword123\n"
   "ENTER\n"
   "ENTER\n"
   "STRING [END OF SIMULATED OUTPUT]\n"
   "ENTER\n"
   "ENTER\n"
   "STRING This is what a USB HID attack could extract in seconds\n"
   "ENTER\n"
   "STRING if this were a real credential-dumping script instead of\n"
   "ENTER\n"
   "STRING a demo. Lock unattended ports, disable untrusted USB HID,\n"
   "ENTER\n"
   "STRING and use endpoint protection to defend against this.\n"},
};

namespace script_library {

bool allExamplesOnDisk() {
  for (size_t i = 0; i < sizeof(EXAMPLES) / sizeof(EXAMPLES[0]); ++i) {
    storage::Ref ref;
    if (!storage::parseRef(String(EXAMPLES[i].name), ref)) return false;
    if (!storage::exists(ref)) return false;
  }
  return true;
}

void installIfNeeded() {
  if (allExamplesOnDisk()) return;
  for (size_t i = 0; i < sizeof(EXAMPLES) / sizeof(EXAMPLES[0]); ++i) {
    storage::Ref ref;
    if (!storage::parseRef(String(EXAMPLES[i].name), ref)) continue;
    storage::writeFile(ref, String(EXAMPLES[i].body));
  }
  File f = SPIFFS.open("/examples/.installed", FILE_WRITE);
  if (f) { f.print("1"); f.close(); }
}

String listJson() {
  String j = "[";
  bool first = true;
  for (size_t i = 0; i < sizeof(EXAMPLES) / sizeof(EXAMPLES[0]); ++i) {
    if (!first) j += ",";
    first = false;
    j += "\"" + String(EXAMPLES[i].name) + "\"";
  }
  j += "]";
  return j;
}

String listSpiffsOnlyJson() {
  return storage::listAllScriptsJson();
}

String listCombinedJson() {
  String j = listJson();
  String spiffs = storage::listAllScriptsJson();
  if (spiffs.length() <= 2) return j;
  String inner = spiffs.substring(1, spiffs.length() - 1);
  if (!inner.length()) return j;
  if (j.length() <= 2) return spiffs;
  j.remove(j.length() - 1);
  j += ",";
  j += inner;
  j += "]";
  return j;
}

bool readFirmware(const String &name, String &out) {
  for (size_t i = 0; i < sizeof(EXAMPLES) / sizeof(EXAMPLES[0]); ++i) {
    if (name == EXAMPLES[i].name) {
      out = String(EXAMPLES[i].body);
      return true;
    }
  }
  return false;
}

bool readExample(const String &name, String &out) {
  if (readFirmware(name, out)) return true;
  storage::Ref ref;
  if (storage::parseRef(name, ref) && storage::exists(ref)) {
    out = storage::readFile(ref);
    return true;
  }
  return false;
}

}
