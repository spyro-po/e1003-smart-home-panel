// Renderuje prawdziwy src/ui.h z danymi DEMO (syntetyczne) i wypisuje polecenia rysowania.
#include <cstring>
#include "esphome/core/hal.h"
#include "esphome/core/time.h"
#include "esphome/components/display/display.h"
#include "entities_gen.h"
#include "icons_gen.h"
#include "ui.h"
uint32_t g_millis = 1000000;
namespace esphome { namespace display { std::map<std::string, std::map<uint32_t,int>> g_widths; } }
using namespace ui;
static esphome::display::BaseFont fclock{"f_clock",190,false}, fxl{"f_xl",120,false}, fl{"f_l",64,false}, fm{"f_m",44,false},
  fs{"f_s",32,false}, fxs{"f_xs",26,false}, icl{"f_ic_l",120,true}, icm{"f_ic_m",80,true}, ics{"f_ic_s",48,true}, ftemp{"f_temp",88,false};
static void st(Ent e,const char*s){ set_state(e,s); }
static void cv(Ent e,const char*s,float p){ set_state(e,s); set_num(e,F_POS,p,1); }
static void cl(Ent e,const char*s,float c,float t){ set_state(e,s); set_num(e,F_CUR,c,.1f); set_num(e,F_TGT,t,.1f); }
static void nm(Ent e,float v){ set_num(e,F_NUM,v,.1f); }
static const char *NOW_ISO = "2026-11-23T14:35:00+01:00";
static void demo() {  // DANE SYNTETYCZNE - tylko do podglądu
  cv(E_COVER_SALON,"open",100); cv(E_COVER_KUCHNIA,"open",100); cv(E_COVER_SYPIALNIA,"open",60);
  cv(E_COVER_BIANKA,"closed",0); cv(E_COVER_MILA,"closed",0); cv(E_COVER_LAZIENKA,"open",100);
  cl(E_AC_SALON,"cool",23.4f,23); cl(E_AC_BIANKA,"off",22.8f,NAN); cl(E_AC_MILA,"off",21.8f,NAN);
  cl(E_HEATING,"heat",21.8f,22); cl(E_DHW,"off",44.5f,45);
  for (Ent e : {E_AC_SALON,E_AC_BIANKA,E_AC_MILA}) { set_num(e,F_TMIN,16,.1f); set_num(e,F_TMAX,30,.1f); set_num(e,F_TSTEP,1,.01f); }
  set_text(E_AC_SALON,T_ACTION,"cooling"); set_text(E_AC_SALON,T_FAN,"auto");
  st(E_POMPA,"on"); st(E_SKIMMER,"off"); st(E_WENTYLATOR,"off"); st(E_ZAWOR_WODY,"on");
  st(E_LIGHT_SALON,"on"); st(E_LIGHT_SPOT_SALON,"off"); st(E_LIGHT_SYPIALNIA,"off"); st(E_TV_SALON,"playing");
  nm(E_TEMP_TARAS,2.5f); nm(E_HUM_TARAS,76); nm(E_TEMP_SALON,22.9f); nm(E_HUM_SALON,48); nm(E_TEMP_SYPIALNIA,21.7f); nm(E_HUM_SYPIALNIA,55.8f);
  nm(E_TEMP_BIANKA,22.8f); nm(E_HUM_BIANKA,50); nm(E_TEMP_MILA,21.8f); nm(E_HUM_MILA,47); nm(E_TEMP_LAZIENKA,23.1f); nm(E_HUM_LAZIENKA,61); nm(E_PM25_OUT,1);
  nm(E_CO2_SALON,612); nm(E_CO2_SYPIALNIA,745); /* Bianka: niedostępne (NaN) */
  nm(E_TEMP_BASEN,17.4f);
  nm(E_POWER_PRALKA,412); nm(E_POWER_SUSZARKA,0); nm(E_POWER_DOM,612);
  st(E_STATUS_PRALKA,"rinsing"); st(E_PRALKA_REMAINING,"2026-11-23T15:30:00+01:00");
  st(E_WEATHER,"partlycloudy"); nm(E_WEATHER,3.0f);
  // iteracja 5 (DANE SYNTETYCZNE): Wienia, jakość powietrza Airly, energia miesięczna
  st(E_WIENIA,"heat_cool"); set_num(E_WIENIA,F_CUR,19.5f,.2f); set_num(E_WIENIA,F_TGT,20.0f,.1f); set_text(E_WIENIA,T_ACTION,"heating");
  set_text(E_WIENIA,T_MODES,"['heat_cool', 'off']"); nm(E_TEMP_WIENIA,19.4f);
  set_num(E_AIR_CAQI,F_NUM,78.3f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"high");
  set_text(E_AIR_CAQI,T_ADVICE,"Jakość powietrza jest zła! Osoby chore, starsze, kobiety w ciąży oraz małe dzieci powinny unikać przebywania na wolnym powietrzu.");
  set_num(E_AIR_PM1,F_NUM,35.2f,.1f); nm(E_PM25_OUT,62.3f); set_num(E_AIR_PM10,F_NUM,72.0f,.1f);
  set_num(E_AIR_TEMP,F_NUM,3.0f,.1f); set_num(E_AIR_HUM,F_NUM,91.4f,.1f); set_num(E_AIR_PRESS,F_NUM,1005.1f,.1f);
  set_num(E_ENERGY_MONTH,F_NUM,317.6f,.1f); set_text(E_ENERGY_MONTH,T_UNIT,"kWh");
  st(E_VACUUM,"docked"); set_num(E_VACUUM,F_FEAT,31676,.5f); nm(E_VAC_BATTERY,87); st(E_VAC_CHARGING,"off");
}
int main(int argc,char**argv){
  if (FILE*f=fopen(argv[1],"r")) { char n[32]; unsigned cp,w; while(fscanf(f,"%31s %u %u",n,&cp,&w)==3) esphome::display::g_widths[n][cp]=w; fclose(f); }
  const char*scene=argv[2]; demo();
  Fonts F{&fclock,&fxl,&fl,&fm,&fs,&fxs,&icl,&icm,&ics,&ftemp};
  esphome::ESPTime t; t.hour=14; t.minute=35; t.day_of_month=23; t.month=11; t.day_of_week=2; t.timestamp=iso_to_epoch(NOW_ISO);
  esphome::display::Display d; int batt=78; ha_connected=true;
  auto render=[&]{ draw(d,F,t,batt); };
  auto tapa=[&](int x,int y){ g_millis+=2000; touch(x,y); render(); };
  auto S_=[&](const char*n){ return !strcmp(scene,n); };
  render();
  if(S_("home")){}
  else if(S_("vac_docked")){}
  else if(S_("vac_cleaning")){ st(E_VACUUM,"cleaning"); nm(E_VAC_BATTERY,64); }
  else if(S_("vac_charging")){ st(E_VAC_CHARGING,"on"); nm(E_VAC_BATTERY,41); }
  else if(S_("vac_paused")){ st(E_VACUUM,"paused"); nm(E_VAC_BATTERY,58); }
  else if(S_("vac_returning")){ st(E_VACUUM,"returning"); nm(E_VAC_BATTERY,22); }
  else if(S_("vac_unavailable")){ st(E_VACUUM,"unavailable"); }
  else if(S_("vac_error")){ st(E_VACUUM,"error"); nm(E_VAC_BATTERY,35); }
  else if(S_("vac_confirm")){ tapa(1739,1270); }
  else if(S_("vac_pending")){ tapa(1739,1270); tapa(1394,930); }
  else if(S_("vac_detail")){ tapa(1500,1150); }
  else if(S_("vac_detail_cleaning")){ st(E_VACUUM,"cleaning"); nm(E_VAC_BATTERY,64); render(); tapa(1500,1150); }
  else if(S_("vac_detail_paused")){ st(E_VACUUM,"paused"); render(); tapa(1500,1150); }
  else if(S_("vac_detail_offline")){ ha_connected=false; render(); tapa(1500,1150); }
  else if(S_("vac_detail_pending")){ tapa(1500,1150); tapa(M+10+0,570+10); tapa(948+10,10); /* Start->(bez potw.) */ }
  else if(S_("wienia")){ page=P_WIENIA; }
  else if(S_("wienia_off")){ st(E_WIENIA,"off"); set_text(E_WIENIA,T_ACTION,"off"); page=P_WIENIA; }
  else if(S_("wienia_cold")){ nm(E_TEMP_WIENIA,-12.5f); set_num(E_WIENIA,F_CUR,-11.5f,.1f); set_num(E_WIENIA,F_TGT,5.5f,.1f); set_text(E_WIENIA,T_ACTION,"idle"); page=P_WIENIA; }
  else if(S_("wienia_nomodes")){ set_text(E_WIENIA,T_MODES,""); set_text(E_WIENIA,T_ACTION,""); page=P_WIENIA; }
  else if(S_("wienia_unavailable")){ st(E_WIENIA,"unavailable"); nm(E_TEMP_WIENIA,NAN); page=P_WIENIA; }
  else if(S_("wienia_pending")){ page=P_WIENIA; render(); tapa(1872-32-210, 292+280+24+150); }   // przycisk + (nastawa w górę)
  else if(S_("home_wienia_off")){ st(E_WIENIA,"off"); set_text(E_WIENIA,T_ACTION,"off"); }
  else if(S_("home_wienia_cold")){ nm(E_TEMP_WIENIA,-12.5f); set_text(E_WIENIA,T_ACTION,"idle"); }
  else if(S_("home_wienia_unavailable")){ st(E_WIENIA,"unavailable"); nm(E_TEMP_WIENIA,NAN); }
  else if(S_("air")){ page=P_AIR; }
  else if(S_("air_good")){ set_num(E_AIR_CAQI,F_NUM,18.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"very low"); set_text(E_AIR_CAQI,T_ADVICE,"Jakość powietrza jest bardzo dobra. Skorzystaj z okazji i wyjdź na spacer."); set_num(E_AIR_PM1,F_NUM,4,.1f); nm(E_PM25_OUT,6.1f); set_num(E_AIR_PM10,F_NUM,9,.1f); set_num(E_AIR_TEMP,F_NUM,21.5f,.1f); set_num(E_AIR_HUM,F_NUM,48,.1f); page=P_AIR; }
  else if(S_("air_medium")){ set_num(E_AIR_CAQI,F_NUM,62.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"medium"); set_text(E_AIR_CAQI,T_ADVICE,"Jakość powietrza jest umiarkowana. Osoby wrażliwe powinny ograniczyć wysiłek na zewnątrz."); page=P_AIR; }
  else if(S_("air_veryhigh")){ set_num(E_AIR_CAQI,F_NUM,112.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"very high"); page=P_AIR; }
  else if(S_("air_extreme")){ set_num(E_AIR_CAQI,F_NUM,187.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"extreme"); set_num(E_AIR_PM1,F_NUM,120,.1f); nm(E_PM25_OUT,210.4f); set_num(E_AIR_PM10,F_NUM,355,.1f); set_num(E_AIR_TEMP,F_NUM,-12.3f,.1f); set_num(E_AIR_PRESS,F_NUM,988.4f,.1f); page=P_AIR; }
  else if(S_("air_nodata")){ set_num(E_AIR_CAQI,F_NUM,NAN,.1f); set_num(E_AIR_PM1,F_NUM,NAN,.1f); nm(E_PM25_OUT,NAN); set_num(E_AIR_PM10,F_NUM,NAN,.1f); set_num(E_AIR_TEMP,F_NUM,NAN,.1f); set_num(E_AIR_HUM,F_NUM,NAN,.1f); set_num(E_AIR_PRESS,F_NUM,NAN,.1f); page=P_AIR; }
  else if(S_("air_longadvice")){ std::string a; for(int i=0;i<40;i++) a+="Długa porada Airly o jakości powietrza. "; set_text(E_AIR_CAQI,T_ADVICE,a); page=P_AIR; }
  else if(S_("home_air_good")){ set_num(E_AIR_CAQI,F_NUM,18.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"very low"); }
  else if(S_("home_air_low")){ set_num(E_AIR_CAQI,F_NUM,42.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"low"); }
  else if(S_("home_air_medium")){ set_num(E_AIR_CAQI,F_NUM,62.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"medium"); }
  else if(S_("home_air_veryhigh")){ set_num(E_AIR_CAQI,F_NUM,112.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"very high"); }
  else if(S_("home_air_extreme")){ set_num(E_AIR_CAQI,F_NUM,187.0f,.1f); set_text(E_AIR_CAQI,T_LEVEL,"extreme"); }
  else if(S_("home_air_nodata")){ set_num(E_AIR_CAQI,F_NUM,NAN,.1f); }
  else if(S_("home_energy_nounit")){ set_text(E_ENERGY_MONTH,T_UNIT,""); }
  else if(S_("home_energy_long")){ set_num(E_POWER_DOM,F_NUM,12345,1); set_num(E_ENERGY_MONTH,F_NUM,12345.6f,.1f); }
  else if(S_("diag")){ page=P_DIAG; cal_stage=0; }
  else if(S_("diag_step2")){ page=P_DIAG; cal_stage=1; diag_rx=1700; diag_ry=200; diag_x=170; diag_y=200; }
  else if(S_("diag_done")){ page=P_DIAG; cal_stage=2; touch_mode=2; diag_rx=1700; diag_ry=200; diag_x=172; diag_y=200; }
  else if(S_("home_wifi_down")){ wifi_ok=false; ha_connected=false; }
  else if(S_("acs")){ page=P_ACS; }
  else if(S_("home_summer")){ season_mode=1; }
  else if(S_("home_washer_end")){ st(E_STATUS_PRALKA,"end"); st(E_PRALKA_REMAINING,"2026-11-23T13:10:00+01:00"); nm(E_POWER_PRALKA,0); }
  else if(S_("home_washer_stale")){ st(E_STATUS_PRALKA,"rinsing"); st(E_PRALKA_REMAINING,"2026-11-23T14:00:00+01:00"); }
  else if(S_("home_offline")){ ha_connected=false; cv(E_COVER_BIANKA,"unavailable",NAN); st(E_AC_MILA,"unavailable"); nm(E_TEMP_TARAS,NAN); nm(E_CO2_SALON,NAN); nm(E_TEMP_SYPIALNIA,NAN); }
  else if(S_("salon")){ page=P_SALON; }
  else if(S_("sypialnia")){ page=P_SYPIALNIA; }
  else if(S_("bianka")){ page=P_BIANKA; }
  else if(S_("milena")){ page=P_MILENA; }
  else if(S_("lazienka")){ page=P_LAZIENKA; }
  else if(S_("ogrod")){ page=P_OGROD; }
  else if(S_("ogrod_summer")){ season_mode=1; page=P_OGROD; }
  else if(S_("gosp")){ page=P_GOSP; }
  else if(S_("covers")){ page=P_COVERS; }
  else if(S_("cover_detail")){ page=P_COVERS; render(); tapa(M+2*(586+G)+10,184+10); }
  else if(S_("cover_detail_closed")){ page=P_COVERS; render(); tapa(M+10,184+(554+G)+10); }
  else if(S_("climate_detail")){ page=P_ACS; render(); tapa(M+10,184+10); }
  else if(S_("climate_detail_off")){ page=P_ACS; render(); tapa(M+(586+G)+10,184+10); }
  else if(S_("confirm")){ page=P_GOSP; render(); tapa(M+2*(586+G)+10,184+10+(554+G)); }
  else if(S_("pending")){ page=P_SALON; render(); tapa(M+10,184+554+G+10); }
  printf("{\"o\":\"begin\"}\n");
  hits.clear(); render();
}
