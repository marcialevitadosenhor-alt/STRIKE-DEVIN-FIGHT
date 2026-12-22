#include "combat.hpp"
#include <algorithm>
namespace strike {
namespace {
constexpr std::array<CharacterSpec, kRosterSize> kRoster{{
{CharacterId::Joao,"JOÃO","Personagem principal; mochila; transformação em Joker/Coringa",true},
{CharacterId::Gamer,"GAMER","Personagem gamer original",true},
{CharacterId::ChimpanzeeSuit,"CHIMPANZÉ DE TERNO","Chimpanzé com terno original",true},
{CharacterId::OriginalFour,"ORIGINAL 04 - AGUARDANDO REFERÊNCIA","Slot reservado; não substituir",true},
{CharacterId::NeonRonin,"NEON RONIN","Novo personagem original",false},
{CharacterId::Amazonia,"GUARDIÃO AMAZÔNICO","Novo personagem original",false},
{CharacterId::Vortex,"VORTEX","Novo personagem original",false},
{CharacterId::IronPulse,"IRON PULSE","Novo personagem original",false},
{CharacterId::Mirage,"MIRAGE","Novo personagem original",false},
{CharacterId::Tempest,"TEMPEST","Novo personagem original",false},
{CharacterId::Nova,"NOVA","Novo personagem original",false},
{CharacterId::Sentinel,"SENTINEL","Novo personagem original",false},
{CharacterId::Echo,"ECHO","Novo personagem original",false},
{CharacterId::Titan,"TITAN","Novo personagem original",false},
{CharacterId::Cipher,"CIPHER","Novo personagem original",false},
{CharacterId::Ember,"EMBER","Novo personagem original",false},
}};
int damage_for(Action action) {
 switch(action) { case Action::Light:return 45; case Action::Heavy:return 90; case Action::Kick:return 70;
 case Action::Grab:return 110; case Action::Special:return 155; case Action::Counter:return 85; default:return 0; }
}
}
const std::array<CharacterSpec,kRosterSize>& roster(){return kRoster;}
void reset(Fighter& f,CharacterId c){f=Fighter{};f.character=c;}
void tick(Fighter& f){if(f.stun_frames>0)--f.stun_frames;if(f.combo_window>0)--f.combo_window;else f.combo_count=0;if(f.special_cooldown>0)--f.special_cooldown;f.guarding=false;}
void perform(Fighter& a,Fighter& d,Action action){
 if(a.health<=0||d.health<=0||a.stun_frames>0)return;
 if(action==Action::Transform){if(a.character==CharacterId::Joao)a.transformed=!a.transformed;return;}
 if(action==Action::Guard){a.guarding=true;return;} if(action==Action::None)return;
 if(action==Action::Special){if(a.meter<50||a.special_cooldown>0)return;a.meter-=50;a.special_cooldown=90;}
 if(action==Action::Counter&&!a.guarding)return;
 int damage=damage_for(action);
 if(a.transformed&&a.character==CharacterId::Joao&&action==Action::Special)damage+=35;
 if(d.guarding&&action!=Action::Grab)damage=std::max(1,damage/5);else if(action==Action::Grab)d.guarding=false;
 d.health=std::max(0,d.health-damage);a.meter=std::min(100,a.meter+damage/3+5);
 if(a.combo_window>0)++a.combo_count;else a.combo_count=1;
 a.combo_window=45;d.stun_frames=(action==Action::Heavy||action==Action::Grab||action==Action::Special)?18:8;
}
Action choose_ai_action(const Fighter& ai,const Fighter& opponent,std::uint32_t frame){
 if(ai.health<=0||ai.stun_frames>0)return Action::None;
 if(opponent.combo_window>0&&frame%5==0)return Action::Guard;
 if(ai.meter>=50&&ai.special_cooldown==0&&frame%11==0)return Action::Special;
 switch(frame%4){case 0:return Action::Heavy;case 1:return Action::Guard;case 2:return Action::Kick;default:return Action::Light;}
}
void update_result(Match& m){if(m.p1.health<=0&&m.p2.health<=0)m.result=RoundResult::Draw;else if(m.p2.health<=0)m.result=RoundResult::PlayerOneWins;else if(m.p1.health<=0)m.result=RoundResult::PlayerTwoWins;else m.result=RoundResult::Ongoing;}
}
