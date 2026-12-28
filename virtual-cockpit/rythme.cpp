// Combien d'images par seconde arrivent vraiment dans le compteur de la voiture, hors du jeu : le jeu tourne à 60, l'aiguille bouge à chaque image.
#include <windows.h>
HANDLE cible;
#define CIBLE cible
#include "module.cpp"
#include <timeapi.h>
#pragma comment(lib,"winmm.lib")
static std::vector<double> arrivees,ages;static double dernierEtat;static int tailleL,tailleH;static std::atomic<uint64_t> grandNo{0};
int main(int n,char** v) {
    SetConsoleOutputCP(CP_UTF8);vise_host_api_v1 h{};h.log=[](void*,vise_log_level_t,vise_str_view_t t) { printf("      %.*s\n",int(t.len),t.data); };
    h.emit_event=[](void*,vise_str_view_t,vise_str_view_t,auto) { return decltype(h.emit_event(nullptr,{},{},0)){}; };api=&h;if (n>1 && v[1][0]=='1') timeBeginPeriod(1);
    creerImage=[](void*,const char*,uint32_t l,uint32_t k,const uint8_t*,size_t,uint64_t* c) -> vise_status_t { arrivees.push_back(instant());tailleL=l;tailleH=k;*c=1;return VISE_OK; };
    std::thread guet([] { std::shared_ptr<Vue> a;while (!fin) { { std::lock_guard g(verrou);if (grande && grande!=a) a=grande,grandNo++; }Sleep(1); } });ecranL=2560;ecranH=1440;cartographe=std::thread(cartographier);peintre=std::thread(peindre);for (int i=0;i<150 && !mondeLu;i++) Sleep(20);int rate=0;
    struct Cas { const char* nom;int page,grand,visible; };
    for (auto c:{Cas{"compteur, contacts",2,0,0},Cas{"compteur, GPS",0,0,0},Cas{"compteur + agrandi, GPS",0,1,1}}) {
        arrivees.clear();const uint64_t g0=grandNo;const double t0=instant();double pas=t0;int i=0;
        while (instant()-t0<4) {
            char j[700];snprintf(j,sizeof j,"{\"ecran\":1,\"toile\":1462,\"visible\":%d,\"grand\":%d,\"fondu\":1,\"large\":0.4125,\"x0\":0.22,\"y0\":0.58,\"x1\":0.78,\"y1\":0.58,\"x2\":0.78,\"y2\":0.96,\"x3\":0.22,\"y3\":0.96,\"page\":%d,\"mode\":1,\"accent\":14889787,\"relief\":1,\"style\":3,\"grands\":1,\"tours\":%.0f,\"vitesse\":%.1f,\"essence\":0.7,\"x\":%.2f,\"y\":1455.2,\"cap\":%.2f,\"zoom\":1,\"marque\":\"OBEY\",\"modele\":\"Animus\"}",c.visible,c.grand,c.page,1500+2500*(1+std::sin(i*.05)),60+i*.1,1925.8+i*.3,i*.1);
            etat(nullptr,sv("x"),{j,strlen(j)});envoyerTexture();i++;pas+=1/60.;while (instant()<pas) { if (pas-instant()>.002) Sleep(1);else YieldProcessor(); }
        }
        std::vector<double> e;for (size_t k=20;k<arrivees.size();k++) if (arrivees[k]-t0>1) e.push_back((arrivees[k]-arrivees[k-1])*1e3);std::sort(e.begin(),e.end());double s=0;for (double x:e) s+=x;const double moy=e.empty() ? 9999 : s/e.size();const double ag=(grandNo-g0)/4.;
        printf("%-26s %dx%d : %.0f images par seconde ; une image tient %.0f ms en moyenne, %.0f au pire (1 fois sur 100 : %.0f)\n",c.nom,tailleL,tailleH,1000/moy,moy,e.empty() ? 0 : e.back(),e.empty() ? 0 : e[e.size()*99/100]);if (c.grand) printf("%-26s afficheur agrandi : %.0f images par seconde\n","",ag);rate+=1000/moy<50;
    }
    arreter();guet.join();printf(rate ? "RATE : trop peu d'images par seconde\n" : "RYTHME BON\n");return rate;
}
