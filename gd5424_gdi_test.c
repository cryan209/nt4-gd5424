/* Original Win32 test program for NT4 CL-GD5424 packed bank switching.
 * Execute only in a disposable 800x600x8bpp guest; paints the desktop. */
#include <windows.h>
#define W 800
#define H 600
static DWORD *src, *dst;
static HDC screen,dcsrc,dcdst;
static HBITMAP bmsrc,bmdst;
static HANDLE report;
static const COLORREF colours[]={RGB(0,0,0),RGB(255,0,0),RGB(0,255,0),RGB(255,255,0),RGB(0,0,255),RGB(255,0,255),RGB(0,255,255),RGB(255,255,255)};
static DWORD dib(COLORREF c){return ((c&255)<<16)|(c&0xff00)|((c>>16)&255);}
static void out(const char *s){DWORD n=0,w;while(s[n])++n;WriteFile(report,s,n,&w,0);}
static void num(DWORD x){char b[12];int n=0;do{b[n++]='0'+x%10;x/=10;}while(x);while(n){char s[2]={b[--n],0};out(s);}}
static void verify(const char *name){
 DWORD bad=0; int x,y;
 BOOL ok=BitBlt(dcdst,0,0,W,H,screen,0,0,SRCCOPY); GdiFlush();
 for(y=0;y<H;y++)for(x=0;x<W;x++)if((dst[y*W+x]&0xffffff)!=src[y*W+x])bad++;
 out(name);out(": blit=");num(ok);out(" mismatches=");num(bad);out("/480000\r\n");
}
void mainCRTStartup(void){
 BITMAPINFO bmi; HBRUSH brush[8]; int x,y,i; RECT r; HGDIOBJ prevsrc,prevdst;
 BYTE *p=(BYTE*)&bmi;for(i=0;i<sizeof(bmi);i++)p[i]=0;
 report=CreateFileA("C:\\VGATEST.TXT",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
 screen=GetDC(0);out("Screen ");num(GetDeviceCaps(screen,HORZRES));out("x");num(GetDeviceCaps(screen,VERTRES));out(" bpp=");num(GetDeviceCaps(screen,BITSPIXEL));out("\r\n");
 if(GetDeviceCaps(screen,HORZRES)!=W||GetDeviceCaps(screen,VERTRES)!=H||GetDeviceCaps(screen,BITSPIXEL)!=8)ExitProcess(2);
 bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=W;bmi.bmiHeader.biHeight=-H;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
 dcsrc=CreateCompatibleDC(screen);dcdst=CreateCompatibleDC(screen);
 bmsrc=CreateDIBSection(screen,&bmi,DIB_RGB_COLORS,(void**)&src,0,0);bmdst=CreateDIBSection(screen,&bmi,DIB_RGB_COLORS,(void**)&dst,0,0);
 if(!src||!dst){out("DIB allocation failed\r\n");ExitProcess(3);}
 prevsrc=SelectObject(dcsrc,bmsrc);prevdst=SelectObject(dcdst,bmdst);
 for(i=0;i<8;i++)brush[i]=CreateSolidBrush(colours[i]);
 // Use deliberately awkward rectangles crossing the 16/32 KiB boundaries.
 for(y=0;y<H;y+=7)for(x=0;x<W;x+=13){
   i=((x/13)+3*(y/7))&7;r.left=x;r.top=y;r.right=x+13;r.bottom=y+7;
   if(r.right>W)r.right=W;if(r.bottom>H)r.bottom=H;FillRect(screen,&r,brush[i]);
 }
 for(y=0;y<H;y++)for(x=0;x<W;x++)src[y*W+x]=dib(colours[((x/13)+3*(y/7))&7]);
 verify("GDI solid rectangles");
 // Pixel-resolution source with colours at all bank-boundary offsets.
 for(y=0;y<H;y++)for(x=0;x<W;x++)src[y*W+x]=dib(colours[(x+3*y+(x>>4)+(y>>3))&7]);
 out("DIB to screen blit=");num(BitBlt(screen,0,0,W,H,dcsrc,0,0,SRCCOPY));out("\r\n");verify("DIB round trip");
 // Overlapping vertical copy; exact comparison against memmove semantics.
 out("Overlapping screen blit=");num(BitBlt(screen,0,1,W,H-1,screen,0,0,SRCCOPY));out("\r\n");
 for(y=H-1;y>=1;y--)for(x=0;x<W;x++)src[y*W+x]=src[(y-1)*W+x];
 verify("Overlapping screen blit readback");
 CloseHandle(report);Sleep(5000);InvalidateRect(0,0,TRUE);
 SelectObject(dcsrc,prevsrc);SelectObject(dcdst,prevdst);DeleteObject(bmsrc);DeleteObject(bmdst);DeleteDC(dcsrc);DeleteDC(dcdst);ReleaseDC(0,screen);ExitProcess(0);
}
