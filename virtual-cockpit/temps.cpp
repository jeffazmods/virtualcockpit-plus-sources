#include <windows.h>
HANDLE cible;
#define CIBLE cible
#include "module.cpp"
int main() {
    SetConsoleOutputCP(CP_UTF8);vise_host_api_v1 h{};h.log=[](void*,vise_log_level_t,vise_str_view_t) {};h.emit_event=[](void*,vise_str_view_t,vise_str_view_t,auto) { return decltype(h.emit_event(nullptr,{},{},0)){}; };api=&h;
    cartographe=std::thread(cartographier);for (int i=0;i<150 && !mondeLu;i++) Sleep(20);Dessin d,dg;d.monde=dg.monde=&monde;
    for (int page:{0,2}) {
        char j[600];snprintf(j,sizeof j,"{\"ecran\":1,\"visible\":1,\"opacite\":0.7,\"page\":%d,\"mode\":1,\"accent\":14889787,\"relief\":1,\"style\":3,\"tours\":3000,\"vitesse\":60,\"essence\":0.7,\"x\":1925.8,\"y\":1455.2,\"cap\":10,\"zoom\":1,\"marque\":\"OBEY\",\"modele\":\"Animus\"}",page);etat(nullptr,sv("x"),{j,strlen(j)});Sleep(700);std::shared_ptr<Plaque> p;Etat e;{ std::lock_guard g(verrou);p=plaque;e=cmd.e; }
        auto mesure=[&](const char* n,Dessin& q,const Etat& k,float ec) { double t=0;for (int i=0;i<90;i++) { Etat f=k;f.tours+=i*20;f.cap+=i*.1f;const double a=instant();q.cockpit(f,p.get(),ec);if (i>=60) t+=instant()-a; }printf("page %d %-12s échelle %.2f : %.1f ms\n",page,n,ec,t/30*1e3); };
        mesure("voiture",d,e,1024/CockpitL);for (int s=1;s<=2;s++) mesure("agrandi",dg,agrandi(e,s),1.10f);mesure("agrandi",dg,agrandi(e,SPORT),1.f);
    }
    arreter();
}
