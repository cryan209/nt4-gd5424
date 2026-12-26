#include <windows.h>
static void say(const char *s) {
 DWORD n=0, written;
 while(s[n])++n;
 WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),s,n,&written,0);
}
void mainCRTStartup(void) {
 const char *p="C:\\WINNT\\SYSTEM32\\drivers\\cirrus.sys";
 const char *backup="C:\\WINNT\\SYSTEM32\\drivers\\cirrus.stock";
 const char *staged="C:\\WINNT\\SYSTEM32\\drivers\\cirrus.new";
 if (!CopyFileA(p,backup,TRUE)) { say("Backup failed.\r\n");ExitProcess(1);}
 if (!CopyFileA("D:\\cirrus.sys",staged,FALSE)) { say("Copy failed.\r\n");ExitProcess(2);}
 if (!MoveFileExA(staged,p,MOVEFILE_DELAY_UNTIL_REBOOT|MOVEFILE_REPLACE_EXISTING)) { say("Schedule failed.\r\n");ExitProcess(3);}
 say("Test driver staged. Restart to apply. Original backed up.\r\n");
 ExitProcess(0);
}
