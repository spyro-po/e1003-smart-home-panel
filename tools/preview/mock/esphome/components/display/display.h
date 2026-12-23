// Atrapa Display: zamiast rysować, zapisuje polecenia (JSON lines) na stdout.
#pragma once
#include <cstdio>
#include <cstdint>
#include <string>
#include <map>
#include <cmath>
#include <vector>
namespace esphome {
struct Color { uint8_t r,g,b; constexpr Color(): r(0),g(0),b(0){} constexpr Color(uint8_t R,uint8_t G,uint8_t B): r(R),g(G),b(B){} };
namespace display {
inline bool g_quiet = false;  // true = nie wypisuj poleceń rysowania (testy)
// Nagrywanie poleceń rysowania na potrzeby testów (g_record = true): prostokąty i teksty z kolorem.
struct RecRect { int x, y, w, h, c; };
struct RecText { int x, y; std::string font, text; int c; };
inline bool g_record = false;
inline std::vector<RecRect> g_rects;
inline std::vector<RecText> g_texts;
enum class TextAlign { TOP_LEFT, TOP_CENTER, TOP_RIGHT, CENTER_LEFT, CENTER, CENTER_RIGHT, BASELINE_LEFT, BASELINE_CENTER, BASELINE_RIGHT, BOTTOM_LEFT, BOTTOM_CENTER, BOTTOM_RIGHT };
struct BaseFont { const char *name; int size; bool icon; };
extern std::map<std::string, std::map<uint32_t,int>> g_widths;  // font -> codepoint -> px
inline int text_w(const BaseFont *f, const char *s) {
  if (f->icon) return f->size;
  auto &tbl = g_widths[f->name]; int w = 0;
  for (const unsigned char *p=(const unsigned char*)s; *p;) {
    uint32_t cp; int n;
    if (*p<0x80){cp=*p;n=1;} else if((*p&0xE0)==0xC0){cp=((*p&0x1F)<<6)|(p[1]&0x3F);n=2;}
    else if((*p&0xF0)==0xE0){cp=((*p&0x0F)<<12)|((p[1]&0x3F)<<6)|(p[2]&0x3F);n=3;}
    else {cp=((*p&7)<<18)|((p[1]&0x3F)<<12)|((p[2]&0x3F)<<6)|(p[3]&0x3F);n=4;}
    auto it=tbl.find(cp); w += it!=tbl.end()? it->second : (int)(f->size*0.6); p+=n;
  }
  return w;
}
class Display {
 public:
  void fill(Color c){ if(g_quiet) return; printf("{\"o\":\"fill\",\"c\":%d}\n", c.r); }
  void filled_rectangle(int x,int y,int w,int h,Color c){ if(g_record) g_rects.push_back({x,y,w,h,c.r}); if(g_quiet) return; printf("{\"o\":\"rect\",\"x\":%d,\"y\":%d,\"w\":%d,\"h\":%d,\"c\":%d}\n",x,y,w,h,c.r); }
  void filled_circle(int x,int y,int r,Color c){ if(g_quiet) return; printf("{\"o\":\"circ\",\"x\":%d,\"y\":%d,\"r\":%d,\"c\":%d}\n",x,y,r,c.r); }
  void print(int x,int y,BaseFont*f,Color c,TextAlign a,const char*t){ if(g_record) g_texts.push_back({x,y,f->name,t,c.r}); if(g_quiet) return;
    std::string e; for(const char*p=t;*p;p++){ if(*p=='"'||*p=='\\') e+='\\'; e+=*p; }
    printf("{\"o\":\"text\",\"x\":%d,\"y\":%d,\"f\":\"%s\",\"a\":%d,\"c\":%d,\"t\":\"%s\"}\n",x,y,f->name,(int)a,c.r,e.c_str()); }
  void get_text_bounds(int x,int y,const char*t,BaseFont*f,TextAlign,int*x1,int*y1,int*w,int*h){ *x1=x;*y1=y;*w=text_w(f,t);*h=(int)(f->size*1.2); }
};
}}
