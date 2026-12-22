#include <cstdint>
#include <cstdio>
#include "combat.hpp"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/splash.h"
#include "xsdk/text.h"
using namespace strike;
namespace {
constexpr std::uint32_t kBuffers=2,kSwapInterval=1,kFrameTimeoutMs=5000,kBackground=0xFF101522;
void line(int x,int y,const char* s,std::uint32_t color=0xFFFFFFFF){xsdk_text_draw(x,y,1,color,s);}
void menu(std::uint32_t height,std::size_t selected){
 line(36,24,"STRIKE DEVIN FIGHT",0xFFFFB347);line(36,54,"PROTOTIPO 01 - SELECAO DE LUTADOR");
 const auto& chars=roster();
 for(std::size_t i=0;i<chars.size();++i){char s[96];std::snprintf(s,sizeof(s),"%c %02u  %.*s",i==selected?'>':' ',unsigned(i+1),int(chars[i].name.size()),chars[i].name.data());line(52,94+int(i)*24,s,i==selected?0xFFFFD166:0xFFB9C4D0);}
 line(36,int(height)-48,"DPAD: ESCOLHER  A: CONFIRMAR  BACK: SAIR",0xFF76D7C4);
}
void fight(std::uint32_t height,const Match& m,const char* status){
 char s[128];const auto& names=roster();line(36,24,"STRIKE DEVIN FIGHT - ARENA DE TESTE",0xFFFFB347);
 const auto& p=names[std::size_t(m.p1.character)];std::snprintf(s,sizeof(s),"P1 %-24.*s HP %4d / %d",int(p.name.size()),p.name.data(),m.p1.health,kMaxHealth);line(36,74,s,0xFF7CFC98);
 const auto& q=names[std::size_t(m.p2.character)];std::snprintf(s,sizeof(s),"CPU %-22.*s HP %4d / %d",int(q.name.size()),q.name.data(),m.p2.health,kMaxHealth);line(36,108,s,0xFFFF8585);
 std::snprintf(s,sizeof(s),"METER P1 %d%%   COMBO %d   DEVIN: %s",m.p1.meter,m.p1.combo_count,m.p1.transformed?"JOKER":"NORMAL");line(36,154,s,0xFFFFD166);
 line(36,210,status);line(36,int(height)-76,"X: SOCO  Y: FORTE  RB: CHUTE  B: AGARRAO",0xFFB9C4D0);
 line(36,int(height)-50,"LB: DEFESA  RT: ESPECIAL  LT: TRANSFORMAR  BACK: MENU",0xFF76D7C4);
}
}
int main(){
 xsdk_log_write("STRIKE: starting Xbox 360 RGH prototype");xsdk_splash_show(1200);
 NTSTATUS st=xsdk_gpu_open();if(!NT_SUCCESS(st)){xsdk_log_write("gpu_open failed: 0x%08X",unsigned(st));return 1;}
 std::uint32_t w=0,h=0;st=xsdk_present_open(XSDK_DISPLAY_720P,kBuffers,kSwapInterval,&w,&h);
 if(!NT_SUCCESS(st)){xsdk_log_write("present_open failed: 0x%08X",unsigned(st));xsdk_gpu_close();return 1;}
 st=xsdk_text_open();if(!NT_SUCCESS(st)){xsdk_log_write("text_open failed: 0x%08X",unsigned(st));xsdk_present_close();xsdk_gpu_close();return 1;}
 std::size_t selected=0;Match m;reset(m.p1,CharacterId::Joao);reset(m.p2,CharacterId::Gamer);
 bool playing=false,up_last=false,down_last=false;char status[96]="SELECIONE UM PERSONAGEM";
 for(;;){
  INPUT_STATE input{};XamInputGetState(0,0,&input);const auto b=input.gamepad.buttons;
  if(b&INPUT_GAMEPAD_BACK){if(playing){playing=false;std::snprintf(status,sizeof(status),"SELECIONE UM PERSONAGEM");}else break;}
  std::uint32_t address=0;st=xsdk_present_begin(&address,kFrameTimeoutMs);if(!NT_SUCCESS(st)){xsdk_log_write("present_begin failed: 0x%08X",unsigned(st));break;}
  xsdk_gpu_set_target(w,h);
  if(!playing){
   bool up=(b&INPUT_GAMEPAD_DPAD_UP)!=0,down=(b&INPUT_GAMEPAD_DPAD_DOWN)!=0;
   if(up&&!up_last)selected=(selected+kRosterSize-1)%kRosterSize;
   if(down&&!down_last)selected=(selected+1)%kRosterSize;
   up_last=up;down_last=down;
   if(b&INPUT_GAMEPAD_A){reset(m.p1,roster()[selected].id);reset(m.p2,CharacterId::Gamer);m.result=RoundResult::Ongoing;m.frame=0;playing=true;std::snprintf(status,sizeof(status),"LUTA INICIADA - CPU CONTROLADA POR IA");}
   menu(h,selected);
  }else{
   ++m.frame;tick(m.p1);tick(m.p2);Action action=Action::None;
   if((b&INPUT_GAMEPAD_LEFT_SHOULDER)&&(b&INPUT_GAMEPAD_X))action=Action::Counter;
   else if(b&INPUT_GAMEPAD_X)action=Action::Light;else if(b&INPUT_GAMEPAD_Y)action=Action::Heavy;
   else if(b&INPUT_GAMEPAD_RIGHT_SHOULDER)action=Action::Kick;else if(b&INPUT_GAMEPAD_B)action=Action::Grab;
   else if(b&INPUT_GAMEPAD_LEFT_SHOULDER)action=Action::Guard;else if(input.gamepad.right_trigger>160)action=Action::Special;
   else if(input.gamepad.left_trigger>160)action=Action::Transform;
   Action ai=choose_ai_action(m.p2,m.p1,m.frame);if(ai==Action::Guard)perform(m.p2,m.p1,Action::Guard);
   if(action==Action::Guard)perform(m.p1,m.p2,Action::Guard);
   if(action==Action::Counter){perform(m.p1,m.p1,Action::Guard);perform(m.p1,m.p2,Action::Counter);}
   else if(action!=Action::Guard)perform(m.p1,m.p2,action);
   if(ai!=Action::Guard)perform(m.p2,m.p1,ai);
   update_result(m);if(m.result==RoundResult::PlayerOneWins)std::snprintf(status,sizeof(status),"VITORIA! BACK PARA VOLTAR AO MENU");
   else if(m.result==RoundResult::PlayerTwoWins)std::snprintf(status,sizeof(status),"FIM DE ROUND - BACK PARA VOLTAR AO MENU");
   fight(h,m,status);
  }
  xsdk_gpu_resolve(address,w,h,kBackground);xsdk_present_end();
 }
 xsdk_text_close();xsdk_present_close();st=xsdk_gpu_close();if(!NT_SUCCESS(st))xsdk_log_write("gpu_close failed: 0x%08X",unsigned(st));
 xsdk_log_write("STRIKE: clean exit");return 0;
}
