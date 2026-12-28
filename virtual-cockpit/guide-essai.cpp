// Un trajet par les vraies routes, comme le script l'envoie (relu chaque seconde, points espacés au-delà de 100) : combien de fois l'indication change-t-elle pour rien ?
#include <windows.h>
#include <algorithm>
using std::min;using std::max;
#include <gdiplus.h>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>
#include <string>
#include "carte.h"
Guide guide;
extern int dense,trop;extern bool ancre;
std::vector<Lieu> envoyer(const std::vector<Lieu>& r) {
    const int total=int(r.size()),pas=total<=trop ? 1 : (total-dense+trop-dense-1)/(trop-dense);std::vector<Lieu> o;auto mets=[&](int i) { if (i<total) o.push_back({std::round(r[i].x*10)/10,std::round(r[i].y*10)/10}); };
    if (ancre) { for (int i=0;i<total;i++) if (i<dense || (total-1-i)%pas==0) mets(i); }
    else for (int k=0;k<min(total,trop);k++) mets(total<=trop || k<dense ? k : dense-1+int(std::floor((k-dense+1)*(total-dense)/float(trop-dense)+.5f)));
    return o;
}
int dense=100,trop=200;bool ancre=true;
int main(int nb,char** arg) { if (nb>1) dense=30,trop=60;if (nb>2) ancre=false;
    std::vector<Troncon> r;if (auto o=fopen("modeles/routes.bin","rb")) { Troncon q;while (fread(&q,sizeof q,1,o)==1) r.push_back(q);fclose(o); }
    auto cle=[](Lieu q) { return std::pair<int,int>(int(q.x*10),int(q.y*10)); };std::map<std::pair<int,int>,std::vector<Lieu>> g;float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
    for (auto& q:r) { g[cle(q.a)].push_back(q.b);g[cle(q.b)].push_back(q.a);x0=min(x0,q.a.x);x1=max(x1,q.a.x);y0=min(y0,q.a.y);y1=max(y1,q.a.y); }
    printf("%zu troncons, %.0f x %.0f m\n",r.size(),x1-x0,y1-y0);srand(5);int trajets=0,flips=0,sauts=0;float km=0;
    for (int essai=0;essai<200 && trajets<12;essai++) {
        const Lieu dep=r[rand()*7%r.size()].a;std::map<std::pair<int,int>,float> co;std::map<std::pair<int,int>,Lieu> pr;std::set<std::tuple<float,float,float>> fi;co[cle(dep)]=0;fi.insert({0.f,dep.x,dep.y});Lieu loin=dep;float dm=0;
        while (!fi.empty()) { auto [d,x,y]=*fi.begin();fi.erase(fi.begin());Lieu c{x,y};if (d>co[cle(c)]) continue;if (d>dm) dm=d,loin=c;for (auto q:g[cle(c)]) { float z=d+std::hypot(q.x-x,q.y-y);auto i=co.find(cle(q));if (i==co.end() || z<i->second-.01f) { co[cle(q)]=z;pr[cle(q)]=c;fi.insert({z,q.x,q.y}); } } }
        if (dm<2000) continue;std::vector<Lieu> t;for (Lieu c=loin;;c=pr[cle(c)]) { t.insert(t.begin(),c);if (cle(c)==cle(dep)) break; }trajets++;km+=dm/1000;
        // La voiture suit le trajet à 72 km/h, 2,5 m à droite de l'axe, et ondule un peu.
        std::vector<Lieu> vu;size_t seg=0;float s=0;double T=0;Virage av;Lieu pt{};float ad=0;bool a0=false;int f0=flips,s0=sauts;
        for (int k=0;;k++,T+=1/60.) {
            s+=20/60.f;while (seg+1<t.size()) { const float l=std::hypot(t[seg+1].x-t[seg].x,t[seg+1].y-t[seg].y);if (s<l) break;s-=l;seg++; }if (seg+2>=t.size()) break;
            const float l=max(.01f,std::hypot(t[seg+1].x-t[seg].x,t[seg+1].y-t[seg].y)),ux=(t[seg+1].x-t[seg].x)/l,uy=(t[seg+1].y-t[seg].y)/l,e=2.5f+std::sin(float(T)*.7f);static Lieu v;const Lieu but{t[seg].x+ux*s+uy*e,t[seg].y+uy*s-ux*e};if (!k) v=but;v.x+=(but.x-v.x)*.06f;v.y+=(but.y-v.y)*.06f;
            if (k%60==0) { const size_t d=seg>0 ? seg-1 : 0;vu=envoyer({t.begin()+d,t.end()}); }
            if (!k) guide={};const auto w=guide.suivre(vu,v);const Lieu p=w.sens ? vu[w.i] : Lieu{};
            // Changement légitime : le tournant annoncé vient d'être passé (il restait moins de 25 m).
            // Légitime : le virage annoncé vient d'être passé (il restait moins de 8 m) et le suivant prend sa place. Tout le reste est une hésitation.
            const bool meme=a0 && w.sens==av.sens && (!w.sens || std::hypot(p.x-pt.x,p.y-pt.y)<12),passe=a0 && av.sens && ad<8 && !(w.sens && w.dist<8 && meme);
            if (a0 && !meme && !passe) { flips++;printf("  t=%.2f %s: %+d a %.0f m -> %+d a %.0f m\n",T,k%60==0 ? "RELU " : "",av.sens,ad,w.sens,w.dist); }
            else if (meme && w.sens && std::fabs(w.dist-ad)>8) { sauts++;printf("  t=%.2f %s: saut %.0f -> %.0f m\n",T,k%60==0 ? "RELU " : "",ad,w.dist); }
            av=w;pt=p;ad=w.sens ? w.dist : 0;a0=true;
        }
        printf("trajet %d : %.1f km, %zu points : %d changements pour rien, %d sauts de distance\n",trajets,dm/1000,t.size(),flips-f0,sauts-s0);
    }
    printf("TOTAL %d trajets, %.0f km : %d changements pour rien, %d sauts\n",trajets,km,flips,sauts);
}
