-- Le vrai script avec un faux jeu : emballe par test.sh, SCRIPT(vise) le lance.
local tic, dech, recu, garde, bas, juste, appels = nil, nil, {}, {}, {}, {}, {}
local V = {dedans = true, marque = 1, annee = 2020, vit = 0, tours = 800, moteur = false, station = 11, radio = true, modele = "0xA", vue = true, derriere = false, lacet = 0}
local TXT = {[1] = "Obey", [2] = "Karin", [3] = "Übermacht", [33] = "Vapid", [9] = "Animus", [10] = "Emotion 98.3", [11] = "Vice City FM", [77] = "Mia"}
local faux = {
    ["PLAYER::PLAYER_PED_ID"] = function() return "moi" end, ["PED::GET_VEHICLE_PED_IS_USING"] = function() return if V.dedans then "auto" .. V.marque .. V.annee else "rien" end, ["ENTITY::DOES_ENTITY_EXIST"] = function() return true end,
    ["ENTITY::GET_ENTITY_MODEL"] = function() return V.modele end, ["VEHICLE::_GET_VEHICLE_MAKE_NAME_HASH"] = function() return V.marque end, ["VEHICLE::_GET_VEHICLE_YEAR_FROM_MODEL"] = function() return V.annee end, ["VEHICLE::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL"] = function() return 9 end,
    ["VISE::_GET_TEXT_LABEL"] = function(h, b) local s = TXT[h]; if not s then return 0 end; buffer.writestring(b, 0, s); return #s end, ["VEHICLE::GET_VEHICLE_ESTIMATED_MAX_SPEED"] = function() return 60 end, ["ENTITY::_GET_ENTITY_MASS"] = function() return V.masse or 1800 end, ["ENTITY::GET_ENTITY_FORWARD_VECTOR"] = function() return 0, 1, V.pente or 0 end, ["VEHICLE::_GET_NUM_AVAILABLE_VEHICLE_GEARS"] = function() return 8 end,
    ["VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING"] = function() return V.moteur end, ["ENTITY::GET_ENTITY_SPEED"] = function() return math.abs(V.vit) end, ["ENTITY::GET_ENTITY_SPEED_VECTOR"] = function() return 0, V.vit, 0 end, ["VEHICLE::GET_VEHICLE_ENVEFF_SCALE"] = function() return V.tours end,
    ["ENTITY::GET_ENTITY_COORDS"] = function(h) return if h == "moi" then 1 + (V.loin or 0) else 1, 2, 3 end, ["AUDIO::GET_NUM_UNLOCKED_RADIO_STATIONS"] = function() return 2 end, ["AUDIO::GET_RADIO_STATION_NAME"] = function(i) return 10 + i end, ["AUDIO::_GET_ENTITY_RADIO_IS_ON"] = function() return V.radio end, ["AUDIO::_GET_ENTITY_RADIO_STATION"] = function() return V.station end,
}
faux["PAD::_SET_PAD_TRIGGER_EFFECT"] = function(f, v) V.r2 = if f == 0xD8343560 then v else -1 end; faux["PAD::_CLEAR_PAD_TRIGGER_EFFECT"] = function(f) if f == 0xD8343560 then V.r2 = nil end end
faux["CAMERA::_IS_IN_FULL_FIRST_PERSON_MODE"] = function() return V.vue end
faux["CAMERA::IS_GAMEPLAY_CAM_RENDERING"] = function() return not V.scene end
faux["GRAPHICS::GET_SCREEN_ASPECT_RATIO"] = function() return 16/9 end
faux["CAMERA::GET_FINAL_RENDERED_CAM_COORD"] = function() return -0.4, 0.2, 0.7 end
faux["ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS"] = function(_, x, y, z) return x, y, z end
faux["ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS"] = function(_, x, y, z) return x, y, z end
-- Une vraie caméra : à la place des yeux, tournée vers l'avant.
faux["GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD"] = function(x, y, z, a, b) if V.derriere then return false end; local ex, ey = x + 0.4, y - 0.2 - V.oy; local d = ey*math.cos(V.lacet) - ex*math.sin(V.lacet); x = ex*math.cos(V.lacet) + ey*math.sin(V.lacet) - 0.4; if d < 0.1 then return false end; local sx, sy = 0.5 + (x + 0.4)/d*0.8, 0.5 - (z - 0.7)/d*1.4; if sx < 0 or sx > 1 or sy < 0 or sy > 1 then return false end; buffer.writef32(a, 0, 0.5 + (x + 0.4)/d*0.8); buffer.writef32(b, 0, 0.5 - (z - 0.7)/d*1.4); return true end
faux["CAMERA::GET_FINAL_RENDERED_CAM_ROT"] = function() return 0, 0, V.lacet end
V.oy, V.avance, V.os, V.pied = 0, 0, true, 0
faux["ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS"] = function(_, x, y, z) return x, y + V.oy + V.avance, z end
faux["CAMERA::GET_FINAL_RENDERED_CAM_COORD"] = function() return -0.4, 0.2 + V.oy, 0.7 end
faux["0x7F9A6E15A1DEBEED"] = function() if V.os == "faux" then return 900, 900, 0 end; if V.os then return 0, V.oy, 0 end; return nil end
faux["0xE3EDB5DDBDE4CB12"] = function() return 0, 0, 0 end
faux["ENTITY::GET_ENTITY_HEADING"] = function() return math.pi/2 end
local ecoute
local oreilles = {}
local vise = {log = function() end, mm3_64 = function(nom) return if nom == "animus" then "0xda58f0e6efc40711" else "0x" .. nom end, storage = {get = function(k) return garde[k] end, set = function(k, v) garde[k] = if type(v) == "table" then table.clone(v) else v end}, on_tick = function(f) tic = f end, on_unload = function(f) dech = f end,
    native = {available = function() return true end, handle_valid = function(h) return h ~= "rien" end, call = function(nom, _, ...) table.insert(appels, {nom, ...}); local f = faux[nom]; if f then return f(...) end; return nil end},
    events = {emit = function(k, v) for _, x in v do if type(x) == "string" and #x > 4096 then error("string exceeds size limit") end end; if k == "cockpit.etat" and v.noteban and not string.find(v.noteban, "activées", 1, true) then recu.dit = v.noteban end; recu[k] = v end, -- comme VISE, qui arrête alors tout le script
    on = function(k, f) oreilles[k] = f; if k == "cockpit.contacts" then ecoute = f end end},
    input = {is_down = function(k) return bas[k] == true end, just_pressed = function(k) return juste[k] == true end, pad_is_down = function(k) return bas["p" .. k] == true end, pad_axis = function(k) return bas["a" .. k] or (if k == "RT" then V.pied else 0) end}}
garde.places = {["0xDA58F0E6EFC40711"] = {x = -0.9, y = 1, z = 0, l = 0.3, r = 60, i = 0, f = 2}}; garde.reglages = {ecran = 2, suivi = 12, hud = false, cadran = 1, couleur = 1, grands = true, icone = 0, echelle = 80, opacite = 50} -- fixes : les essais ne suivent pas les réglages par défaut ; HUD masqué par le joueur, et des réglages d'une version d'avant
SCRIPT(vise)
local function image(k) for _ = 1, k or 1 do table.clear(appels); tic(1/60) end end
local function voir(ok, q) print((if ok then "ok    " else "RATÉ  ") .. q); assert(ok) end
local function appui(b) bas[b] = true; image(2); bas[b] = nil; image(2) end
local function maj(k) bas.SHIFT = true; if k == "LEFT" or k == "RIGHT" then bas[k] = true else juste[k] = true end; image(); juste[k] = nil; bas[k] = nil; image(); bas.SHIFT = nil end
local function vu(nom) local d; for _, a in appels do if a[1] == nom then d = a end end return d end
local function bloques() local c = 0; for _, a in appels do if a[1] == "PAD::DISABLE_CONTROL_ACTION" then c += 1 end end return c end
local E = function() return recu["cockpit.etat"] end
local function coupe(c) for _, a in appels do if a[1] == "PAD::DISABLE_CONTROL_ACTION" and a[3] == c then return true end end return false end
local function r3() bas.pDPAD_UP = true; image(3); bas.pY = true; image(2); bas.pY = nil; image(); bas.pDPAD_UP = nil; image(2) end -- HAUT tenu + TRIANGLE
image(2); voir(E().visible == 0, "place du compteur pas encore mesurée : rien"); V.moteur = true; image(60); voir(E().visible == 1 and E().page == 7 and E().marque == "OBEY" and E().modele == "Animus", "OBEY 2020, moteur démarré : écran d'accueil")
image(300); voir(E().page == 0 and E().ouvert == 0 and bloques() == 0, "ensuite la page GPS, rien n'est coupé pour le jeu")
bas.pY = true; image(2); voir(E().ouvert == 0 and bloques() == 0, "TRIANGLE sans HAUT : au jeu, il fait descendre de la voiture"); bas.pY = nil; image(2); appui("pRS"); appui("pRS"); voir(E().ouvert == 0, "R3 : plus rien, même deux fois"); image(40)
bas.pDPAD_UP = true; image(3); voir(coupe(0xD51B784F) and coupe(0xFEFAB9B4) and coupe(0xCEFD9220), "HAUT tenu : TRIANGLE ne fait plus descendre"); voir(E().invite == 2, "première personne, HAUT tenu : les deux lignes s'affichent"); voir(not coupe(0x63A0D258), "HAUT tenu : le klaxon (L3) reste au jeu"); bas.pY = true; image(2); bas.pDPAD_UP = nil; maj("C"); image(3); voir(E().ouvert == 0 and coupe(0xD51B784F), "HAUT lâché le premier, afficheur refermé : TRIANGLE reste coupé tant qu'il est tenu"); bas.pY = nil; image(3); voir(bloques() == 0, "TRIANGLE lâché : rendu au jeu"); bas.pDPAD_UP = true; image(3); bas.pY = true; image(2); bas.pY = nil; image(); bas.pDPAD_UP = nil; image(30); voir(E().ouvert == 1 and E().banniere == 1 and bloques() > 200 and string.find(E().noteban, "activées", 1, true) ~= nil, "HAUT + TRIANGLE : ouvert, bannière, boutons coupés"); image(300); voir(E().banniere == 1, "ouvert : la bannière reste"); voir(vu("PAD::SET_CONTROL_VALUE_NEXT_FRAME") == nil, "et le téléphone du jeu ne s'ouvre pas")
voir(not coupe(0x63A0D258) and coupe(0xCBD5B26E), "ouvert : L1 est au cockpit, le klaxon reste au jeu"); bas.pLS = true; bas.pLB = true; image(); bas.pLB = nil; bas.pLS = nil; image(3); voir(not table.find(garde.l1r1 or {}, 0x63A0D258), "L1 et L3 ensemble : le klaxon n'est pas pris pour L1"); appui("pRB")
voir(E().grand == 0, "première personne : ouvert, mais seul le compteur de la voiture le montre")
do local z = E().zoom; r3(); voir(E().ouvert == 0, "HAUT + TRIANGLE : refermé"); r3(); voir(E().ouvert == 1 and E().zoom == z, "ouvrir et fermer ne change pas le zoom de la carte"); voir(E().zoomvu == 0, "sans zoom : pas d'indicateur")
    appui("pDPAD_UP"); image(20); voir(E().zoom > z and E().zoomvu == 1, "zoom : l'indicateur apparaît"); image(90); voir(E().zoomvu > 0 and E().zoomvu < 1, "puis il s'efface en douceur"); image(40); voir(E().zoomvu == 0, "deux secondes après : caché")
    appui("pDPAD_DOWN"); image(20); voir(math.abs(E().zoom - z) < 1e-6 and E().zoomvu == 1, "dézoom : il revient"); image(150) end
appui("pRB"); voir(E().page == 1 and string.find(recu["cockpit.liste"].rangs, "Vice City FM\t") ~= nil, "R1 : page RADIO avec les stations"); appui("pDPAD_DOWN"); voir(E().sel == 1, "bas : station suivante")
bas.pA = true; image(); bas.pA = nil; image(); local b = vu("AUDIO::_PUSH_ENTITY_RADIO_OVERRIDE")[3]; voir(buffer.readu32(b, 12) == 11 and buffer.readi32(b, 8) == 4 and buffer.readi32(b, 36) == -1 and buffer.readu8(b, 49) == 1 and vu("AUDIO::_TURN_ENTITY_RADIO_ON") ~= nil and vu("AUDIO::_CHANGE_ENTITY_RADIO_STATION") == nil and string.find(E().noteban, "Vice City FM") ~= nil, "croix : change la station du jeu, et le dit"); bas.pA = nil; image()
bas.DOWN = true; bas.pDPAD_DOWN = true; image(2); bas.DOWN = nil; bas.pDPAD_DOWN = nil; image(); voir(E().sel == 1, "flèche vue aussi comme manette : pas de double ni de dépassement")
maj("LEFT"); voir(E().page == 0, "Maj+gauche : page précédente"); maj("LEFT"); voir(E().page == 6, "et la première page fait le tour"); appui("pDPAD_RIGHT"); voir(E().accent == 0x2F8CFF and garde.reglages.couleur == 2, "AFFICHAGE : la flèche suffit, la couleur est changée et gardée")
appui("pLB"); voir(E().page == 5 and E().accent == 0x2F8CFF, "L1 : AUDIO"); appui("pLB"); voir(E().page == 4, "L1 : INFOS OBD"); appui("pLB"); voir(E().page == 3 and E().accent == 0x2F8CFF, "L1 : onglet de gauche, la couleur reste sans avoir appuyé sur A"); local m0 = E().mode; appui("pDPAD_RIGHT"); voir(E().mode == m0 and E().sel == m0 + 1, "CONDUITE : la flèche choisit sans changer le mode")
appui("pA"); voir(E().mode == m0 + 1 and garde.reglages.mode == m0 + 2 and string.find(E().noteban, "RACE") ~= nil, "A : confirme le mode"); appui("pDPAD_LEFT"); appui("pA"); voir(E().mode == m0, "A : confirme l'autre mode")
for _ = 1, 3 do appui("pRB") end; voir(E().page == 6, "R1 : onglet de droite"); appui("pA"); voir(E().accent == 0x2F8CFF and garde.reglages.couleur == 2, "A n'y change rien")
maj("C"); image(); voir(E().ouvert == 0 and bloques() == 0, "Maj+C : fermé, tout est rendu au jeu")
do -- les modes : puissance, réponse à la pédale, boîte, dureté de R2, et aucune vitesse limitée
    local function pres(a, b) return math.abs(a - b) < 0.01 end
    local function durete(c) return V.r2 == c end
    local touche = {}; for _, f in {"VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE", "VEHICLE::_SET_VEHICLE_MAXIMUM_AND_MINIMUM_GEAR"} do faux[f] = function() table.insert(touche, f) end end -- jusqu'à la fin des essais
    V.vit = 20; V.tours = 1500; maj("1"); image(); voir(E().mode == 0 and durete(0x8EF6C09B), "Maj+1 : ECO, R2 forte"); V.pied = 1; image(80)
    maj("2"); image(80); voir(E().mode == 1 and durete(0x7347093C), "Maj+2 : NORMAL, R2 moyenne")
    maj("3"); image(80); voir(E().mode == 2 and durete(nil), "Maj+3 : RACE, R2 libre")
    maj("1"); image(); voir(durete(0x8EF6C09B), "retour en ECO : R2 de nouveau forte"); V.moteur = false; image(60); voir(durete(nil), "moteur coupé : R2 libre"); V.moteur = true; image(60); voir(durete(0x8EF6C09B), "rallumé : R2 forte")
    voir(#touche == 0 and E().rapport == "D", "dans les trois modes, ni le moteur ni la boîte ne sont touchés")
    maj("3"); V.pied = 0; V.tours = 2000; image(20)
    -- Banc de puissance : une fausse voiture de 1800 kg, 300 ch à 6000 tr/min, freinée par l'air, avec un passage de rapport. Le mod ne voit que sa vitesse et ses tours.
    do
        voir(E().ch == 0 and E().courbe == "", "RACE : rien d'inventé avant la première accélération")
        local function vrai(t) return 300*math.max(1 - ((t - 6000)/6000)^2, 0) end
        V.pied = 1; V.vit = 5; local r = 200
        for _ = 1, 8 do
            r = 200; V.vit = 5; image(2)
            for i = 1, 60*14 do
                if V.vit*r > 7000 then if r == 200 then r = 120 else break end end
                V.tours = V.vit*r; V.vit += (vrai(V.tours)*735.5 - 300*735.5*(V.vit/60)^3)/(1800*V.vit)/60; image()
            end
        end
        local pire, vus, haut = 0, 0, 0
        for i, x in string.split(E().courbe, ";") do local c, t = tonumber(x), (i - 0.5)*250; haut = math.max(haut, c); if c > 0 and t > 2500 and t < 6700 then vus += 1; pire = math.max(pire, math.abs(c - vrai(t))/300) end end
        print(string.format("banc : %.0f ch mesurés pour 300, écart au pire %.1f %% sur %d régimes", haut, pire*100, vus))
        voir(vus >= 14 and math.abs(haut - 300) < 20 and pire < 0.08, "banc de puissance : la courbe mesurée est celle du moteur")
        local c0 = E().courbe; V.pied = 0; V.tours = 2000; V.vit = 20; image(30); voir(E().ch == 0 and E().courbe == c0, "pied levé : 0 ch, la courbe reste")
        V.pied = 1; for i = 1, 20 do V.vit += 0.7*(i % 2*2 - 1)*3; image() end; voir(E().courbe == c0, "chocs et à-coups : pas dans la courbe"); V.pied = 0; V.vit = 20; image(60*31); voir(garde.bancs["0xA"] == c0, "la courbe est gardée pour ce modèle")
    end
end
bas.pDPAD_UP = true; image(30); 
voir(coupe(0x6777B840) and coupe(0x5572F386) and coupe(0x09ADD391) and coupe(0x360F061B) and not coupe(0xB9F544B0) and not coupe(0x3BD38D43) and E().mode == 2, "HAUT tenu : arme et doigt d'honneur coupés, accélérer et tourner restent"); bas.pRB = true; image(2); bas.pRB = nil; image(); voir(E().mode == 0, "HAUT + R1 : mode suivant"); bas.pDPAD_UP = nil; image(); voir(vu("PAD::SET_CONTROL_VALUE_NEXT_FRAME") == nil and bloques() == 0, "relâché : rendu au jeu, le téléphone ne s'ouvre pas")
faux["PAD::IS_CONTROL_JUST_PRESSED"] = function(_, c) return c == 0x31CBD5FD end; bas.pDPAD_UP = true; image(20); bas.pLB = true; image(2); voir(coupe(0x31CBD5FD) and garde.l1r1[1] == 0x31CBD5FD, "L1 : commande sans nom retenue puis coupée"); bas.pLB = nil; bas.pDPAD_UP = nil; image(3); faux["PAD::IS_CONTROL_JUST_PRESSED"] = nil
do -- mesuré en jeu : un bouton coupé met deux images à redevenir disponible. Un appui simulé plus tôt est perdu.
    bas.pDPAD_UP = true; image(4); bas.pDPAD_UP = nil; local libres, premier, total = 0, 0, 0
    for _ = 1, 20 do image(); if coupe(0x4CF871D0) then libres = 0 else libres += 1 end; local a = vu("PAD::SET_CONTROL_VALUE_NEXT_FRAME"); if a then total += 1; assert(a[3] == 0x4CF871D0); if premier == 0 then premier = libres end end end
    voir(premier > 3 and total == 3, "HAUT court : l'appui est rendu une fois le bouton redevenu disponible, le téléphone s'ouvre")
end
do -- régulateur : deux appuis sur CARRÉ, menus fermés. Une fausse voiture : le gaz pousse, l'air et la pente freinent.
    faux["VEHICLE::GET_DRIVER_OF_VEHICLE"] = function() return V.pilote or "moi" end
    local pente, gaz = 0, 0
    local function rouler(k)
        for _ = 1, k do
            image(); local x = vu("PAD::SET_CONTROL_VALUE_NEXT_FRAME"); gaz = math.max(if x and x[3] == 0xB9F544B0 then x[4] else 0, bas.aRT or 0)
            V.vit = math.max(V.vit + (gaz*6 - 0.0012*V.vit^2 - 0.3 - pente - (bas.aLT or 0)*9)/60, 0)
        end
    end
    local function carre(k, attente) for _ = 1, k do bas.pX = true; rouler(3); bas.pX = nil; rouler(attente or 6) end end
    local function kmh() return V.vit*3.6 end
    V.vit = 90/3.6; carre(1, 60); voir(E().regul == 0, "un appui sur CARRÉ : rien"); V.vit = 90/3.6; carre(1, 40); carre(1); voir(E().regul == 0, "deux appuis trop espacés : rien"); rouler(60)
    V.vit = 5; carre(2); voir(E().regul == 0, "sous 30 km/h : refusé"); rouler(60); V.vit = -12; carre(2); voir(E().regul == 0, "marche arrière : refusé"); rouler(60)
    V.vit = 25; V.pilote = "autre"; carre(2); voir(E().regul == 0, "passager : rien"); V.pilote = nil; rouler(60)
    V.vit = 25; bas.pDPAD_UP = true; carre(2); bas.pDPAD_UP = nil; voir(E().regul == 0, "HAUT tenu : CARRÉ reste à PARLER"); rouler(60)
    V.vit = 90/3.6; carre(2); local cible = E().regul; voir(math.abs(cible - 90) < 3, "deux appuis : le régulateur prend la vitesse du moment")
    rouler(60*8); local pire = 0; for _ = 1, 60*10 do rouler(1); pire = math.max(pire, math.abs(kmh() - cible)) end; voir(pire < 1, string.format("sur le plat : la vitesse est tenue (écart %.1f km/h)", pire))
    pente = 1.5; rouler(60*2); pire = 0; for _ = 1, 60*10 do rouler(1); pire = math.max(pire, math.abs(kmh() - cible)) end; voir(pire < 5 and math.abs(kmh() - cible) < 1.5, string.format("en côte : elle est retrouvée (écart %.1f km/h)", pire)); pente = 0; rouler(60*10)
    bas.aRT = 1; rouler(180); voir(E().regul == cible and kmh() > cible + 20 and vu("PAD::SET_CONTROL_VALUE_NEXT_FRAME") == nil, "R2 : on dépasse, le régulateur attend"); bas.aRT = nil; rouler(60*40); voir(math.abs(kmh() - cible) < 2, "R2 relâché : retour à la vitesse gardée")
    bas.aLT = 0.5; rouler(2); bas.aLT = nil; voir(E().regul == 0 and vu("PAD::SET_CONTROL_VALUE_NEXT_FRAME") == nil, "un coup de frein le coupe"); rouler(60)
    V.vit = 25; carre(2); voir(E().regul > 0, "remis"); rouler(60); carre(2); voir(E().regul == 0, "deux appuis le coupent"); rouler(60)
    V.vit = 25; carre(2); rouler(5); V.vit = 3; rouler(2); voir(E().regul == 0, "un choc le coupe"); rouler(60)
    V.vit = 25; carre(2); V.moteur = false; rouler(2); voir(E().regul == 0, "moteur coupé : coupé"); V.moteur = true; rouler(60)
    V.vit = 25; maj("C"); image(3); while E().page ~= 0 do appui("pRB") end; carre(2); voir(E().regul == 0, "menus ouverts : CARRÉ est aux menus"); maj("C"); image(60); carre(2); voir(E().regul > 0, "menus fermés : il marche")
    V.dedans = false; rouler(5); V.dedans = true; rouler(60); voir(E().regul == 0, "descendu : coupé"); V.vit = 0; image(60)
end
do -- frein à main bloqué : trois appuis sur A à l'arrêt, A tenu une seconde pour le relâcher
    local FREIN, pilote, main = 0x65D24C98, "moi", false
    faux["VEHICLE::GET_DRIVER_OF_VEHICLE"] = function() return pilote end; faux["VEHICLE::_IS_VEHICLE_HANDBRAKE_ON"] = function() return main end
    faux["VEHICLE::SET_VEHICLE_HANDBRAKE"] = function(_, oui) V.pose = oui end
    -- Comme le jeu : le frein retombe à chaque image si on ne le redonne pas.
    local function rouler(k) for _ = 1, k do V.pose = nil; image(); main = V.pose == true or bas.pA == true end end
    local function taper(k, attente) for _ = 1, k do bas.pA = true; rouler(3); bas.pA = nil; rouler(attente or 6) end end
    V.vit = 0; rouler(10); taper(2); rouler(60); voir(V.pose == nil and E().frein == 0, "deux appuis : rien"); taper(1); voir(V.pose == nil, "un troisième, trop tard : rien"); rouler(60)
    V.vit = 5; taper(3); voir(V.pose == nil, "en roulant, trois appuis : rien"); V.vit = 0; rouler(60)
    V.vit = 5; taper(2); V.vit = 0; taper(1); voir(V.pose == nil, "deux en roulant, un à l'arrêt : rien"); rouler(60)
    pilote = "autre"; taper(3); voir(V.pose == nil, "passager : rien"); pilote = "moi"; rouler(60)
    taper(3); rouler(30); voir(V.pose == true and E().frein == 1 and vu("PAD::SET_CONTROL_VALUE_NEXT_FRAME")[3] == FREIN, "trois appuis à l'arrêt : le frein à main reste serré"); V.vit = 2; rouler(120); voir(V.pose == true, "il le reste si la voiture bouge")
    taper(3); voir(V.pose == true, "des appuis courts ne le relâchent pas"); bas.pA = true; rouler(50); voir(V.pose == true, "A tenu moins d'une seconde : toujours serré"); rouler(20); voir(V.pose == nil, "A tenu une seconde : relâché"); bas.pA = nil; rouler(20); voir(E().frein == 0, "le voyant s'éteint")
    V.vit = 0; taper(2); bas.pA = true; rouler(120); voir(V.pose == true, "troisième appui gardé enfoncé : serré, il ne se relâche pas aussitôt"); bas.pA = nil; rouler(5)
    maj("C"); rouler(3); voir(E().ouvert == 1 and V.pose == true and not coupe(FREIN), "afficheur ouvert : toujours serré"); maj("C"); rouler(3)
    V.dedans = false; rouler(60); voir(V.pose == nil, "descendu : le mod n'y touche plus"); V.dedans = true; rouler(60); voir(V.pose == true, "remonté : encore serré"); bas.pA = true; rouler(70); bas.pA = nil; rouler(20); voir(V.pose == nil and E().frein == 0, "et il se relâche")
    maj("C"); rouler(3); while E().page ~= 3 do appui("pRB") end; taper(3); voir(V.pose == nil, "liste ouverte : trois appuis confirment, le frein ne se bloque pas")
    bas.pA = true; image(3); voir(coupe(FREIN), "liste ouverte : un appui court est pour l'afficheur"); image(20); image(); voir(not coupe(FREIN) and coupe(0xB0141808), "liste ouverte : A tenu serre le frein à main, et rien d'autre"); local m = garde.reglages.mode; bas.pA = nil; appui("pDPAD_DOWN"); bas.pA = true; image(20); bas.pA = nil; image(3); voir(garde.reglages.mode == m, "et ne confirme rien")
    while E().page ~= 0 do appui("pRB") end; V.vit = 20; bas.pA = true; image(); voir(not coupe(FREIN), "page GPS : A est au jeu tout de suite"); bas.pA = nil; image(3); bas.pRB = true; image(); voir(coupe(FREIN), "R1 change d'onglet sans freiner"); bas.pRB = nil; image(5); while E().page ~= 6 do appui("pRB") end; bas.pA = true; image(); voir(not coupe(FREIN), "page AFFICHAGE : pareil"); bas.pA = nil; V.vit = 0; maj("C"); rouler(60)
end
do -- phares et portes, lus dans le jeu
    local lampes, portes = {}, {}
    faux["VEHICLE::_GET_LIGHTS_STATE"] = function(_, c) return lampes[c] == true end; faux["VEHICLE::GET_VEHICLE_DOOR_ANGLE_RATIO"] = function(_, i) return portes[i] or 0 end; faux["VEHICLE::_GET_HEADLIGHT_STATE"] = function() return 1 end
    lampes[0x7A890C87] = true; image(10); voir(E().phares == 0, "phares coupés : éteints, même avec les feux arrière"); lampes[0xC6A2C4F2] = true; image(10); voir(E().phares == 1, "feux de croisement"); lampes[0xE3A0BAC9] = true; image(10); voir(E().phares == 2, "feux de route"); lampes[0xE3A0BAC9] = nil; image(10); voir(E().phares == 1, "retour en croisement"); lampes[0xC6A2C4F2] = nil; image(10); voir(E().phares == 0, "éteints")
    for i = 0, 5 do portes[i] = 0.5; image(10); voir(E().porte == 2^i, "ouvrant " .. i .. " seul"); portes[i] = nil end; portes[0] = 1; portes[5] = 1; image(10); voir(E().porte == 33, "avant gauche et coffre ensemble"); portes[0] = 0.02; portes[5] = nil; image(10); voir(E().porte == 0, "tout est fermé")
end
V.vit = -3; image(2); voir(E().rapport == "R", "marche arrière : R"); ecoute({codes = "2215:0000004D 2345:0000FFFF "}); image(40); voir(garde.contacts["0000004D"] == "Mia" and garde.contacts["0000FFFF"] == nil, "contact lu dans le téléphone, code inconnu ignoré")
do -- le téléphone : un faux, qui suit les règles lues dans le programme du jeu. Il n'obéit qu'aux signaux, et à trois boutons.
    TXT[0xA1] = "Dunk"; TXT[0xA2] = "Eddie"; TXT[0xA3] = "Kat"; TXT[0xA4] = "Lorena"; TXT[0xB1] = "Appel entrant"; TXT[0xB2] = "Portable"
    local TEL, REPONDRE, RACCROCHER = 0x4CF871D0, 0x085E9AC1, 0xED3BB0FF
    local LIGNE, CONTACTS, APPELER, RETOUR = 0, 1, 2, 3
    local P = {ecran = "ferme", liste = 2, fiche = 0, etat = 0, sourd = false, muet = false, appels = 0, boude = false, vu = 0}
    faux["MOBILE::_GET_MOBILE_PHONE_MODEL_FOR_PED"] = function() return 0x7E1 end
    -- Vu en jeu : c'est un vrai objet, dans la main droite au volant. Le jeu le crée visible, et le rallume en le levant.
    faux["ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND"] = function() return if P.objet and not P.perdu then "objetTel" else "rien" end; faux["ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND"] = function() return "gobelet" end
    faux["ENTITY::GET_ENTITY_MODEL"] = function(h) return if h == "objetTel" then 0x7E1 elseif h == "gobelet" then 0x123 else V.modele end
    faux["OBJECT::GET_CLOSEST_OBJECT_OF_TYPE"] = function(_, _, _, _, m) return if m == 0x7E1 and P.objet then "objetTel" else "rien" end
    faux["ENTITY::SET_ENTITY_VISIBLE"] = function(h, oui) assert(h == "objetTel"); if P.objet then P.enMain = oui end end
    -- Le geste : le jeu lève la main quand le téléphone s'ouvre, quand ça sonne et quand l'autre décroche, sauf si le module le lui retire (E().mains). P.coupe : le jeu lie le geste au reste.
    local function cache() return P.objet ~= nil and P.enMain == false end
    local TOUS = {[1] = 0xA1, [3] = 0xA2, [5] = 0xA3, [7] = 0xA4} -- les lignes 0, 2, 4 et 6 sont des titres
    local PROPOSES = {[2] = 0xA4, [3] = 0xA1} -- la ligne 0 mène à la liste complète, la 1 est un titre
    local signaux, emettre = {}, vise.events.emit
    vise.events.emit = function(k, v) if k == "cockpit.signal" then signaux[#signaux+1] = v else emettre(k, v) end end
    local dis; dis = function() oreilles["cockpit.appel"]({etat = P.etat, noms = if P.etat == 0 then "" elseif P.etat == 1 then "000000B1 000000A3 " else string.format("%08X ", P.qui or 0xA3), statut = "000000B2", fiche = if P.fiche > 0 and P.liste == 3 then 1 else 0, photo = if P.etat > 0 then 4022345678 else 0, contacts = if P.ecran == "contacts" then 1 else 0})
        if P.ecran == "contacts" then local s, l = "", if P.liste == 3 then TOUS else PROPOSES; for i = 0, 9 do if l[i] then s ..= string.format("%d:%08X=%d ", i, l[i], l[i] - 0x9C) end end; ecoute({codes = s, tous = if P.liste == 3 then 1 else 0}) end end
    local avant, presse, tenu, libre = {}, {}, {}, {}
    faux["PAD::SET_CONTROL_VALUE_NEXT_FRAME"] = function(_, c) presse[c] = true; return true end
    local function jeu()
        if P.objet and P.enMain then P.vu += 1 end
        if P.boude and cache() then table.clear(signaux); presse[RACCROCHER] = nil end
        for _, c in {TEL, REPONDRE, RACCROCHER} do libre[c] = if coupe(c) then 0 else (libre[c] or 0) + 1 end
        local function neuf(c) return presse[c] and not avant[c] and libre[c] > 2 end -- encore coupé il y a deux images : le jeu ne voit pas l'appui
        if presse[TEL] and not coupe(0x5572F386) then P.fuite = true end
        for c in presse do tenu[c] = (tenu[c] or 0) + 1 end; for c in tenu do if not presse[c] then tenu[c] = nil end end
        local long = (tenu[RACCROCHER] or 0) > 20 -- raccrocher demande de garder le bouton
        if P.etat == 1 then if neuf(REPONDRE) then P.etat = 3; P.qui = 0xA3 elseif long then P.etat = 0 end
        elseif P.etat >= 2 then if long then P.etat = 0 end
        elseif P.ecran == "ferme" and neuf(TEL) and not P.sourd then P.ecran = "accueil" end
        for _, s in signaux do
            if P.ecran == "ferme" then -- personne n'écoute
            elseif s.ordre == RETOUR then if P.fiche > 0 then P.fiche = 0 elseif P.ecran == "contacts" and P.liste == 3 then P.liste = 2 elseif P.ecran == "accueil" then P.ecran = "ferme" else P.ecran = "accueil" end
            elseif P.ecran == "accueil" then if s.ordre == CONTACTS then P.ecran = "contacts"; P.liste = 2; P.fiche = 0 end
            elseif P.ecran == "contacts" then
                if s.ordre == APPELER then if P.fiche > 0 and not P.muet then P.etat = 2; P.qui = P.fiche; P.appels += 1; P.ecran = "ferme"; P.fiche = 0 end
                elseif s.ordre == LIGNE and P.fiche == 0 then if P.liste == 2 and s.rang == 0 then P.liste = 3 else P.fiche = (if P.liste == 3 then TOUS else PROPOSES)[s.rang] or 0 end end
            else error("signal envoyé à une autre application") end
        end
        table.clear(signaux); avant = presse; presse = {}
        local moment = if P.etat >= 2 then P.etat elseif P.ecran ~= "ferme" then 1 else 0
        local retire = E().mains == 1; P.main = moment > 0 and not retire
        P.dure = if P.etat >= 2 then (P.dure or 0) + 1 else 0; if retire and P.coupe == "appel" and P.dure > 3 then P.etat = 0 elseif retire and (P.coupe == "aussitôt" or (P.coupe == "ouvert" and (P.objet or 0) > 5)) and P.etat < 2 then P.ecran = "ferme" end
        if P.main then P.leve = (P.leve or 0) + 1 end
        if P.ecran == "ferme" and P.etat < 2 then P.objet = nil; P.enMain = nil else P.objet = (P.objet or 0) + 1; if P.objet == 1 or P.objet == 12 then P.enMain = true end end
    end
    vise.gameui = {phone = {is_open = function() return P.ecran ~= "ferme" end}}
    local function passe(s) for _ = 1, math.floor(s*27) do table.clear(appels); tic(1/27); jeu(); dis() end end
    local function croix() bas.pA = true; passe(0.1); bas.pA = nil; passe(0.02) end
    V.vit = 0; passe(0.5); maj("C"); passe(0.2); while E().page ~= 2 do appui("pRB") end
    P.ecran = "contacts"; P.liste = 3; passe(0.3); P.ecran = "ferme"; passe(1.2); voir(string.find(recu["cockpit.liste"].rangs, "Dunk\t\t\t5") ~= nil and recu["cockpit.liste"].page == 2, "contacts lus dans le téléphone, avec leur photo")
    voir(P.vu > 5 and not cache(), "téléphone ouvert par le joueur : il reste visible"); voir(P.leve > 5, "et dans sa main"); P.vu = 0; P.leve = 0
    appui("pDPAD_DOWN"); appui("pDPAD_DOWN"); croix(); passe(0.2); voir(E().appel == 2 and E().appelNom == "Kat" and E().appelPhoto == 7 and E().appelStatut == "Numérotation…", "A sur un contact : l'encadré s'ouvre tout de suite"); voir(E().avis == nil, "rien de plus en bas à droite")
    passe(7); voir(P.etat == 2 and P.qui == 0xA3 and P.appels == 1 and E().appel == 2 and E().appelNom == "Kat" and E().appelPhoto == 4022345678 and E().appelStatut == "Portable", "le jeu appelle vraiment la bonne personne, une seule fois")
    voir(P.vu == 0 and cache() and P.enMain == false, "appel émis : le téléphone ne se voit jamais, ni à l'écran ni dans la main")
    voir(P.main == false and P.leve == 0 and E().mains == 1, "appel émis : les mains n'ont jamais quitté le volant"); P.etat = 3; passe(0.5); voir(P.main == false and P.etat == 3, "l'autre décroche : les mains y restent, l'appel continue"); P.etat = 2; passe(0.3)
    P.etat = 3; passe(2.5); voir(E().appel == 3 and E().appelStatut == "00:02", "en communication : la durée"); appui("pLB"); passe(0.1); voir(E().page == 1 and E().appel == 0, "la radio reste utilisable pendant l'appel"); appui("pRB"); passe(0.1)
    croix(); passe(2); voir(P.etat == 0 and E().appel == 0, "A : raccroche"); passe(3); voir(E().mains == 0, "appel fini : le geste est rendu au jeu"); appui("pDPAD_DOWN"); appui("pDPAD_DOWN")
    -- Parti d'un téléphone laissé ouvert, sur la fiche d'une autre personne puis dans une autre application.
    P.ecran = "contacts"; P.liste = 2; P.fiche = 0xA1; passe(0.3); croix(); passe(12); voir(P.etat == 2 and P.qui == 0xA3 and P.appels == 2, "téléphone déjà ouvert ailleurs : il est refermé, puis la bonne personne est appelée"); P.etat = 0; passe(0.3)
    -- Une réponse qui ne vient pas ne doit jamais faire partir un deuxième appel.
    P.muet = true; croix(); passe(17); voir(P.appels == 2 and E().appel == 0 and string.find(recu.dit, "impossible") ~= nil and P.ecran == "ferme", "le jeu n'appelle pas : il le dit et range le téléphone"); P.muet = false
    croix(); passe(2.2); voir(P.ecran ~= "ferme", "appel en préparation"); croix(); passe(4); voir(P.etat == 0 and P.appels == 2 and P.ecran == "ferme", "A pendant la numérotation : annulé, téléphone rangé")
    local parti = TOUS[5]; TOUS[5] = nil; croix(); passe(8); voir(P.appels == 2 and string.find(recu.dit, "Kat") ~= nil, "contact disparu du téléphone : personne d'autre n'est appelé"); TOUS[5] = parti; passe(3)
    P.etat = 1; passe(0.2); voir(E().appel == 1 and E().appelNom == "Kat" and E().appelSel == 0, "appel reçu : le nom du contact, pas le titre de la notification"); appui("pDPAD_DOWN"); passe(0.1); voir(E().appelSel == 1, "bas : Refuser"); croix(); passe(2); voir(P.etat == 0, "A : refuse")
    P.etat = 1; passe(0.2); croix(); passe(1.6); voir(P.etat == 3, "A : prend l'appel"); P.etat = 0; P.ecran = "ferme"; passe(0.3)
    -- Appel reçu et pris : le jeu ouvre son téléphone, on ne le voit pas, et il est rangé après.
    P.vu = 0; P.etat = 1; passe(0.2); croix(); passe(0.6); P.ecran = "accueil"; passe(1); voir(P.etat == 3 and P.vu == 0 and cache(), "appel pris : téléphone invisible"); P.etat = 0; passe(3); voir(P.ecran == "ferme" and P.vu == 0 and not cache(), "appel fini : le téléphone est rangé sans se montrer")
    P.ecran = "accueil"; passe(0.3); voir(P.vu > 5, "ensuite le joueur peut l'ouvrir normalement"); P.ecran = "ferme"; passe(0.3)
    -- Vue extérieure : le cockpit ne se voit plus, le téléphone revient.
    P.etat = 3; passe(0.2); P.ecran = "accueil"; passe(0.2); voir(cache(), "en communication : caché"); V.vue = false; passe(0.3); voir(cache() and E().ouvert == 1, "vue extérieure pendant l'appel, afficheur ouvert : le téléphone reste caché"); maj("C"); passe(0.3); voir(not cache(), "afficheur fermé dehors : le téléphone revient"); V.vue = true; passe(3); P.etat = 0; passe(3); while E().ouvert == 0 do maj("C") end; while E().page ~= 2 do appui("pRB") end; appui("pDPAD_DOWN"); appui("pDPAD_DOWN")
    P.perdu = true; P.etat = 3; passe(1); P.vu = 0; passe(1); voir(cache() and P.vu == 0, "téléphone introuvable dans les mains : trouvé autour du joueur, et caché"); P.perdu = nil; P.etat = 0; passe(3)
    -- Vu en jeu : pendant l'appel, le nom est un texte que le module ne sait pas lire. La photo, elle, est celle du contact.
    local vrai = dis
    dis = function() if P.etat < 2 then vrai() else oreilles["cockpit.appel"]({etat = P.etat, noms = "", statut = "00000000", fiche = 0, photo = P.portrait, contacts = 0}) end end
    P.portrait = 7; P.etat = 2; passe(1.5); voir(E().appelNom == "Kat" and E().appelPhoto == 7, "nom illisible : retrouvé par la photo"); P.etat = 0; passe(3)
    P.portrait = 0; croix(); passe(8); voir(P.etat == 2 and E().appelNom ~= "" and E().appelNom == TXT[P.qui], "ni nom ni photo : c'est le contact qu'on vient d'appeler"); P.etat = 0; passe(3); P.etat = 2; passe(1.5); voir(E().appelNom == "", "et il ne reste pas pour l'appel suivant"); P.etat = 0; passe(3); dis = vrai
    -- Le jeu ferme le téléphone avec le geste : on attend alors que l'appel soit parti.
    local n0 = P.appels; P.coupe = "ouvert"; croix(); passe(10); voir(P.appels == n0 + 1 and P.etat == 2 and P.main == false, "geste lié au téléphone ouvert : l'appel part quand même, une seule fois"); P.coupe = nil; P.etat = 0; passe(3)
    -- Secours : caché, le téléphone ne répond pas. Il se montre plutôt que de rater l'appel.
    local avantAppels = P.appels; P.boude = true; P.vu = 0; croix(); passe(16); voir(P.appels == avantAppels + 1 and P.etat == 2 and P.vu > 0, "caché, il n'obéit pas : il se montre et l'appel part, une seule fois")
    P.etat = 3; passe(20); voir(cache(), "l'appel parti, il se cache de nouveau"); croix(); passe(8); voir(P.etat == 0, "raccrocher ne marche pas caché : deuxième essai téléphone visible"); P.boude = false; passe(3)
    maj("C"); P.etat = 1; passe(0.2); bas.pDPAD_UP = true; passe(0.2); voir(E().appel == 1 and bloques() == 2 and not coupe(0x4CF871D0), "cockpit fermé : l'encadré s'affiche et Haut décroche comme d'habitude"); bas.pDPAD_UP = nil
    -- Le téléphone n'est caché que cockpit ouvert.
    P.etat = 3; P.ecran = "accueil"; P.vu = 0; passe(1); voir(E().ouvert == 0 and not cache() and P.vu > 20 and P.enMain ~= false and P.main == true, "cockpit fermé : le téléphone du jeu se voit pendant l'appel")
    r3(); passe(0.3); P.vu = 0; passe(1); voir(E().ouvert == 1 and cache() and P.vu == 0 and P.enMain == false and P.main == false, "HAUT + TRIANGLE pendant l'appel : le téléphone se cache, les mains reviennent au volant")
    passe(0.6); r3(); passe(0.3); voir(E().ouvert == 0 and not cache() and P.enMain == true and P.main == true and E().mains == 0, "HAUT + TRIANGLE : refermé, le téléphone revient dans la main")
    P.etat = 0; passe(8); voir(P.ecran == "accueil", "cockpit fermé : le mod ne range pas le téléphone du joueur"); P.ecran = "ferme"; passe(0.3); maj("C"); passe(0.2)
    P.coupe = "appel"; croix(); passe(8); voir(P.etat == 0, "geste lié à l'appel : celui-ci tombe"); passe(6); local n1 = P.appels; croix(); passe(8); voir(P.appels == n1 + 1 and P.etat == 2 and P.main == true, "le suivant n'est plus coupé : on ne touche plus au geste"); P.coupe = nil; P.etat = 0; passe(4)
    P.sourd = true; croix(); passe(19); voir(E().appel == 0 and string.find(recu.dit, "impossible") ~= nil, "le téléphone ne s'ouvre pas : il s'arrête et le dit"); voir(not P.fuite, "pendant l'appui simulé, les autres boutons restent coupés"); passe(0.2); while E().page ~= 6 do appui("pRB") end; maj("C"); passe(0.2); faux["PAD::SET_CONTROL_VALUE_NEXT_FRAME"] = nil; vise.gameui = nil; vise.events.emit = emettre
end
do -- À la demande et Bluetooth++ dans la page RADIO
    local verrou = {[0x8B857015] = true} -- l'épisode 403 n'est pas encore débloqué
    for _, c in {0x89B9A10B, 0x5C7CC68E, 0xF647FA26, 0xC90E1FB3} do verrou[c] = true end -- toute l'émission Final Act non plus
    TXT[0x4229204A] = "Drunk Kings"; TXT[0x38485E07] = "Episode 402"; TXT[0x089DF7D7] = "Episode 404"
    local son = 0; faux["AUDIO::GET_CURRENT_TRACK_SOUND_NAME"] = function(s) return if s == 0x48548C26 then son else 0 end
    faux["AUDIO::_IS_RADIO_STATION_TRACK_LIST_UNLOCKED"] = function(s, e) return s ~= 0x48548C26 or verrou[e] == true end -- malgré son nom, dit vrai quand c'est verrouillé
    local choix, emettre = nil, vise.events.emit; vise.events.emit = function(k, v) if k == "bluetooth.choix" then choix = v else emettre(k, v) end end
    local function tous(nom) local l = {}; for _, a in appels do if a[1] == nom then l[#l+1] = a end end return l end
    local function croix() bas.pA = true; image(); bas.pA = nil; image() end
    local function rangs() return string.split(recu["cockpit.liste"].rangs, "\n") end
    maj("C"); while E().page ~= 1 do appui("pRB") end
    local r = rangs(); voir(#r == 7 and string.find(r[3], "^Drunk Kings\tÀ la demande") ~= nil and not string.find(table.concat(r), "Final Act"), "À la demande : les émissions débloquées suivent les stations, rien pour Bluetooth++ absent")
    appui("pDPAD_DOWN"); appui("pDPAD_DOWN"); croix(); local b, l = vu("AUDIO::_PUSH_ENTITY_RADIO_OVERRIDE")[3], tous("AUDIO::_ADD_RADIO_STATION_TRACK_LIST")
    voir(buffer.readu32(b, 12) == 0x48548C26 and buffer.readi32(b, 8) == 8 and buffer.readi32(b, 28) == 1 and buffer.readi32(b, 32) == 1 and buffer.readu8(b, 46) == 1 and buffer.readu8(b, 49) == 1, "émission : demandée au lecteur du jeu, comme sa propre roue")
    voir(vu("AUDIO::_FLUSH_RADIO_STATION_TRACK_LIST") ~= nil and #l == 4 and l[1][3] == 0x6478A208 and l[1][5] == true and l[2][3] == 0x41C6DC99 and l[2][5] == false, "ses épisodes débloqués à la suite, le premier d'abord"); image()
    V.station = 0x48548C26; son = 0xE7EEAFB7; image(60); r = rangs(); voir(string.find(r[3], "Drunk Kings\tEpisode 402\tEN LECTURE") ~= nil and E().media == "Drunk Kings   Episode 402", "l'épisode en cours est affiché, sur la page et sous la carte")
    croix(); l = tous("AUDIO::_ADD_RADIO_STATION_TRACK_LIST"); voir(#l == 3 and l[1][3] == 0x41C6DC99 and l[1][5] == true, "A sur l'émission en cours : épisode suivant"); image()
    -- Bluetooth++ présent : sa ligne passe avant toutes les stations.
    oreilles["bluetooth.etat"]({marche = 0}); appui("pLB"); oreilles["bluetooth.etat"]({marche = 0}); appui("pRB"); r = rangs(); voir(#r == 8 and string.find(r[1], "^Bluetooth%+%+\t.*\t1$") ~= nil and string.sub(r[2], -2) == "\t0" and not string.find(r[1], "EN LECTURE"), "Bluetooth++ : en tête, avec son logo")
    for _ = 1, 8 do appui("pDPAD_UP") end; croix(); voir(choix.marche == 1 and vu("AUDIO::_PUSH_ENTITY_RADIO_OVERRIDE") == nil, "A : Bluetooth++ s'allume"); V.radio = false; for _ = 1, 60 do oreilles["bluetooth.etat"]({marche = 1}); image() end
    r = rangs(); voir(string.find(r[1], "EN LECTURE") ~= nil and E().media == "Bluetooth++", "Bluetooth++ allumé : affiché"); choix = nil; appui("pDPAD_DOWN"); oreilles["bluetooth.etat"]({marche = 1}); croix(); voir(choix.marche == 0 and buffer.readu32(vu("AUDIO::_PUSH_ENTITY_RADIO_OVERRIDE")[3], 12) == 10, "choisir une station : Bluetooth++ s'éteint, la station démarre"); image()
    choix = nil; oreilles["bluetooth.etat"]({marche = 1}); bas.pX = true; image(); bas.pX = nil; voir(choix.marche == 0 and choix.silence == 1, "carré : Bluetooth++ s'éteint aussi, sans rendre la radio"); image(120)
    V.radio = true; V.station = 11; image(60); appui("pLB"); appui("pRB"); voir(#rangs() == 7, "Bluetooth++ retiré : sa ligne disparaît"); vise.events.emit = emettre; faux["AUDIO::_IS_RADIO_STATION_TRACK_LIST_UNLOCKED"] = nil; while E().page ~= 6 do appui("pRB") end; maj("C"); image()
end
V.dedans = false; image(40); voir(E().visible == 0 and E().cachemini == 0 and garde.km["0xA"] > 0, "à pied : caché, km gardés"); voir(V.r2 == nil, "à pied : R2 n'est plus durcie")
V.dedans = true; V.marque = 2; image(40); voir(E().visible == 0 and E().cachemini == 0, "KARIN : pas de cockpit, le jeu garde sa mini-carte"); V.marque = 1; V.annee = 1998; image(40); voir(E().visible == 0, "OBEY de 1998 : pas de cockpit"); V.marque = 3; V.annee = 2021; image(120); voir(E().visible == 1 and E().marque == "UBERMACHT", "Übermacht écrit avec son accent : équipée"); V.dedans = false; V.loin = 100; image(70); V.loin = 0; V.dedans = true; V.marque = 33; image(120); voir(E().visible == 1 and E().marque == "VAPID", "Vapid (Dominator) : équipée")
V.marque = 1; V.annee = 2020; image(400)
voir(E().x0 < E().x1 and E().y0 < E().y3 and math.abs((E().x0 + E().x1)/2 - 0.5) < 0.01 and E().y0 > 0.5, "compteur droit devant le conducteur, sous le regard")
V.vue = false; V.vit = 0; image(2); voir(E().visible == 0 and bloques() == 0, "vue extérieure : le cockpit n'existe plus")
do -- vue extérieure, HAUT tenu : le menu du jeu reste, R1 change le mode sans geste du personnage
    voir(E().invite == 0, "vue extérieure, HAUT relâché : pas de ligne de mode"); bas.pDPAD_UP = true; image(5)
    voir(E().invite == 2, "vue extérieure, HAUT tenu : la ligne du mode et celle de Virtualcockpit++ s'affichent")
    voir(coupe(0x6777B840) and coupe(0x5572F386) and coupe(0x09ADD391) and coupe(0xDE794E3E) and coupe(0x110AD1D2) and coupe(0xCBD5B26E), "vue extérieure, HAUT tenu : arme et doigt d'honneur coupés")
    voir(not coupe(0x4CF871D0) and not coupe(0x360F061B) and not coupe(0x72BAD5AA) and not coupe(0x1708C8B9) and not coupe(0xB9F544B0), "HAUT, CARRÉ (« PARLER ») et l'accélérateur restent au jeu")
    local avant = E().mode; bas.pRB = true; image(2); bas.pRB = nil; image(2); voir(E().mode == (avant + 1) % 3 and E().invite == 2, "vue extérieure, HAUT + R1 : mode suivant"); for _ = 1, 2 do bas.pRB = true; image(2); bas.pRB = nil; image(2) end; voir(E().mode == avant, "trois appuis : retour au premier mode")
    bas.pDPAD_UP = nil; image(5); voir(E().invite == 0 and bloques() == 0, "HAUT relâché : la ligne s'en va, tout est rendu au jeu"); bas.pRB = true; image(2); bas.pRB = nil; image(2); voir(E().mode == avant, "R1 seul ne change pas le mode")
end
do -- vue extérieure : l'afficheur agrandi (HUD), masqué au départ, le temps des menus seulement
    voir(E().grand == 0 and garde.reglages.hud == false, "HUD masqué par le joueur : il ne se montre pas"); image(60); voir(E().visible == 0, "et il ne vient pas tout seul")
    r3(); local pas, avant, debut = 0, E().fondu, E().fondu; for _ = 1, 120 do image(); pas = math.max(pas, math.abs(E().fondu - avant)); avant = E().fondu end
    local e = E(); voir(e.ouvert == 1 and e.visible == 1 and e.grand == 1 and e.invite == 0, "vue extérieure, HAUT + TRIANGLE : l'afficheur agrandi s'ouvre"); voir(debut < 0.1 and e.fondu == 1 and pas < 0.05, "il arrive en fondu, sans à-coup")
    voir(math.abs((e.x0 + e.x1)/2 - 0.5) < 1e-6 and math.abs(e.y3 - 1) < 1e-6 and math.abs(e.x1 - e.x0 - 0.44) < 1e-6 and e.y0 > 0.55, "au centre, collé au bas de l'écran"); voir(math.abs(e.opacite - 0.5) < 1e-6 and e.cachemini == 1, "au départ : 50 % d'opacité, mini-carte du jeu cachée"); voir(recu["cockpit.bandeau"] ~= nil, "Subwoofer++ est prévenu : son bandeau passe dans l'afficheur"); voir(math.abs(e.large - (e.x1 - e.x0)) < 1e-6, "sa largeur est donnée au dessin"); voir(bloques() > 200, "ouvert dehors : les boutons sont au cockpit")
    bas.pDPAD_UP = true; image(2); voir(E().invite == 0, "ouvert, un appui court sur HAUT : pas de ligne"); image(30); voir(E().invite == 2, "HAUT gardé : les lignes reviennent"); bas.pDPAD_UP = nil; image(3)
    while E().page ~= 6 do appui("pRB") end; local l = {}; for x in string.gmatch(recu["cockpit.liste"].rangs, "[^\n]+") do l[#l+1] = x end
    voir(#l == 13 and l[6] == "Style des cadrans\t\t‹  Rond  ›" and string.find(l[9], "Échelle du HUD\t\t‹  80 %  ›", 1, true) ~= nil and string.find(l[12], "Icône Sub++\t\t‹  Oui  ›", 1, true) ~= nil and string.find(recu["cockpit.liste"].rangs, "alo", 1, true) == nil and E().halo == nil and E().lueur == nil and string.find(recu["cockpit.liste"].rangs, "Afficheur agrandi", 1, true) == nil and string.find(recu["cockpit.liste"].rangs, "Vue HUD", 1, true) == nil and string.find(l[10], "Opacité\t\t‹  50 %  ›", 1, true) ~= nil and string.find(l[11], "Mini map\t\t‹  Masquer  ›", 1, true) ~= nil, "vue extérieure, AFFICHAGE : les réglages du HUD, sans « Vue HUD »")
    while E().sel < 5 do appui("pDPAD_DOWN") end; local cad = {}; for _ = 1, 4 do appui("pDPAD_RIGHT"); cad[#cad+1] = E().cadran end; voir(table.concat(cad, " ") == "1 2 3 0" and garde.reglages.cadran == 1, "style des cadrans : bords, deux ronds, anguleux, puis rond"); while E().sel < 8 do appui("pDPAD_DOWN") end; local l0 = E().large; appui("pDPAD_RIGHT"); local saut = E().large - l0; image(60); voir(garde.reglages.echelle == 85 and math.abs(E().large - 0.4675) < 1e-4 and saut > 0 and saut < 0.02, "échelle du HUD : 85 %, il grandit en douceur"); for _ = 1, 3 do appui("pDPAD_RIGHT") end; image(60); voir(garde.reglages.echelle == 100 and math.abs(E().large - 0.55) < 1e-4 and math.abs(E().y2 - 1) < 1e-6, "100 % : la taille d'origine, toujours collé au bas"); appui("pDPAD_RIGHT"); image(60); voir(garde.reglages.echelle == 50 and math.abs(E().large - 0.275) < 1e-4, "après 100 %, 50 %"); for _ = 1, 6 do appui("pDPAD_RIGHT") end; image(60); voir(garde.reglages.echelle == 80, "retour à 80 %")
    appui("pDPAD_DOWN"); voir(E().sel == 9, "sur Opacité"); appui("pDPAD_LEFT"); voir(recu["cockpit.liste"].sens == -1, "le dessin sait de quel côté faire glisser la valeur"); voir(garde.reglages.opacite == 40, "opacité : 50, puis 40"); for _ = 1, 2 do appui("pDPAD_LEFT") end; voir(garde.reglages.opacite == 20 and math.abs(E().opacite - 0.2) < 1e-6, "20 % au plus bas"); appui("pDPAD_LEFT"); voir(garde.reglages.opacite == 100, "sous 20 elle repart de 100"); appui("pDPAD_RIGHT"); voir(garde.reglages.opacite == 20, "et après 100, de 20"); for _ = 1, 6 do appui("pDPAD_RIGHT") end; voir(garde.reglages.opacite == 80 and math.abs(E().opacite - 0.8) < 1e-6 and recu["cockpit.liste"].sens == 1, "opacité : dix de plus à chaque fois"); appui("pDPAD_LEFT"); voir(garde.reglages.opacite == 70, "dix de moins")
    while E().sel < 10 do appui("pDPAD_DOWN") end; appui("pDPAD_RIGHT"); voir(garde.reglages.mini == true and E().cachemini == 0 and string.find(recu["cockpit.liste"].rangs, "Mini map\t\t‹  Afficher  ›", 1, true) ~= nil, "Mini map : Afficher"); appui("pDPAD_LEFT"); voir(garde.reglages.mini == false and E().cachemini == 1, "puis cachée")
    appui("pDPAD_DOWN"); appui("pDPAD_LEFT"); recu["cockpit.bandeau"] = nil; image(30); voir(garde.reglages.basses == false and E().icosub == 0 and recu["cockpit.bandeau"] ~= nil and E().grand > 0 and string.find(recu["cockpit.liste"].rangs, "Icône Sub++\t\t‹  Non  ›", 1, true) ~= nil, "Icône Sub++ : Non, et le bandeau de Subwoofer++ ne revient pas")
    appui("pDPAD_DOWN"); voir(E().sel == 12 and E().raz == -1 and string.find(recu["cockpit.liste"].rangs, "Remettre les km à zéro\t\t‹  Non  ›", 1, true) ~= nil, "km à zéro : Non au départ"); V.vit = 30; image(300); V.vit = 0; image(5); local k0 = E().km; voir(k0 > 0, "des kilomètres au compteur")
    bas.pX = true; image(600); bas.pX = nil; image(2); voir(E().km == k0, "CARRÉ sans « Oui » : rien"); appui("pDPAD_RIGHT"); voir(E().raz == 8, "Oui : il demande de tenir CARRÉ"); bas.pX = true; image(300); voir(E().raz > 2.9 and E().raz < 3.1, "le décompte descend"); bas.pX = nil; image(2); voir(E().raz == 8 and E().km == k0, "relâché : il repart de 8")
    bas.pX = true; image(300); appui("pDPAD_UP"); voir(E().raz == -1, "quitter la ligne annule"); bas.pX = nil; appui("pDPAD_DOWN"); image(2); voir(E().raz == -1, "et il faut redire Oui"); appui("pDPAD_RIGHT"); bas.pX = true; image(485); voir(E().km == 0 and E().raz == 0, "8 secondes : à zéro, et il le dit"); local z = 1; for _, v in garde.km do z = math.min(z, v) end; voir(z == 0, "gardé"); image(200); voir(E().raz == -1, "le message s'en va"); bas.pX = nil; image(2); appui("pDPAD_UP")
    appui("pDPAD_RIGHT"); image(); voir(garde.reglages.basses == true and E().icosub == 1, "Icône Sub++ : Oui"); for _ = 1, 3 do appui("pDPAD_UP") end
    r3(); image(2); voir(E().ouvert == 0 and bloques() == 0 and E().visible == 1, "refermé : les boutons sont rendus tout de suite"); image(100); voir(E().visible == 0 and E().grand == 0, "puis il s'efface, « Vue HUD » étant sur Masquer")
    V.vue = true; image(100); maj("C"); image(100); local f = recu["cockpit.liste"].rangs
    voir(#string.split(f, "\n") == 11 and not string.find(f, "Échelle", 1, true) and not string.find(f, "Opacité", 1, true) and not string.find(f, "Sub++", 1, true), "première personne : les réglages du compteur, sans ceux du HUD")
    while E().sel > 8 do appui("pDPAD_UP") end; while E().sel < 8 do appui("pDPAD_DOWN") end; appui("pDPAD_RIGHT"); voir(garde.reglages.hud == true and string.find(recu["cockpit.liste"].rangs, "Vue HUD\t\t‹  Afficher  ›", 1, true) ~= nil, "Vue HUD : Afficher, gardé sans A"); V.vue = false; image(100); voir(#string.split(recu["cockpit.liste"].rangs, "\n") == 13, "changer de vue change la liste"); maj("C"); image(300); voir(E().banniere == 0, "refermé : la bannière s'en va")
    voir(E().ouvert == 0 and E().visible == 1 and E().grand == 1 and E().fondu == 1 and bloques() == 0, "Afficher : il reste à l'écran, et la manette est au jeu")
    bas.pDPAD_UP = true; image(5); voir(E().invite == 2 and not coupe(0x4CF871D0), "HAUT tenu : les deux lignes, et le menu du jeu"); bas.pDPAD_UP = nil; image(3)
    V.vue = true; image(20); voir(E().grand == 0, "première personne : le HUD s'en va"); image(100); voir(E().visible == 1 and E().grand == 0 and E().ouvert == 0, "il ne reste que le compteur de la voiture")
    r3(); image(30); voir(E().ouvert == 1 and E().grand == 0, "les menus s'ouvrent dans le compteur"); V.vue = false; image(100); voir(E().ouvert == 1 and E().grand == 1 and E().fondu == 1, "retour en vue normale : le HUD revient, menus toujours ouverts"); V.vue = true; image(100); voir(E().ouvert == 1 and E().grand == 0, "et dans l'autre sens"); r3(); V.vue = false; image(100)
    V.scene = true; image(100); voir(E().visible == 0, "cinématique : pas de HUD"); V.scene = nil; image(100); voir(E().visible == 1, "il revient après")
    V.moteur = false; image(3); voir(E().visible == 0, "moteur coupé : pas de HUD"); bas.pDPAD_UP = true; image(3); voir(E().invite == 1 and coupe(0xFEFAB9B4), "moteur coupé : la ligne reste, touche éteinte"); bas.pY = true; image(3); voir(E().ouvert == 0, "et TRIANGLE n'ouvre rien"); bas.pY = nil; bas.pDPAD_UP = nil; image(3); V.moteur = true; image(400)
    V.dedans = false; image(40); voir(E().visible == 0 and E().cachemini == 0, "descendu : pas de HUD, la mini-map du jeu revient"); voir(bloques() == 0, "à pied : rien n'est coupé"); bas.pDPAD_UP = true; image(3); voir(coupe(0xCEFD9220) and bloques() == 2, "à pied, HAUT tenu : on ne monte plus dans une voiture"); bas.pY = true; image(2); bas.pDPAD_UP = nil; image(3); voir(coupe(0xCEFD9220), "HAUT lâché le premier : toujours pas tant que TRIANGLE est tenu"); bas.pY = nil; image(3); voir(bloques() == 0, "tout lâché : rendu au jeu"); bas.pY = true; image(3); voir(bloques() == 0, "TRIANGLE seul : on monte"); bas.pY = nil; V.dedans = true; image(400)
    V.vue = true; image(100); r3(); image(100); while E().page ~= 6 do appui("pRB") end; while E().sel ~= 8 do appui(if E().sel < 8 then "pDPAD_DOWN" else "pDPAD_UP") end; appui("pDPAD_LEFT"); voir(garde.reglages.hud == false, "Vue HUD : Masquer"); appui("pDPAD_UP"); for _ = 1, 3 do appui("pDPAD_RIGHT") end; r3(); V.vue = false; image(100); voir(E().visible == 0 and E().grand == 0, "de nouveau masqué")
    -- La page du menu pause de Subwoofer++ envoie des numéros de ligne : ils ne doivent pas bouger.
    local function pause(k) oreilles["cockpit.reglages"]({ligne = k, sens = 1}); return string.split(recu["cockpit.reglages.etat"].valeurs, ";") end
    local v0 = pause(9); voir(#v0 == 20 and v0[9] == "4" and v0[10] == "0", "menu pause : la ligne de l'ancienne forme ne change plus rien"); voir(pause(10)[10] == "1" and garde.reglages.hud == true and pause(10)[10] == "0", "menu pause : la ligne 10 est toujours Vue HUD"); image(10)
end
V.vue = true; image(60); voir(E().visible == 1, "retour en vue intérieure : il revient")
voir(math.abs(E().x1 - (0.5 + 0.18/(0.62 + math.sin(math.rad(20))*0.36*0.46/2)*0.8)) < 1e-3 and E().y3 > 1, "place calculée = celle du jeu, et le bas qui dépasse de l'écran ne cache rien"); voir(math.abs(E().cap - 90) < 0.01, "cap du jeu en radians : la carte tourne avec la voiture"); local gauche = E().x0; V.lacet = 0.3; image(); voir(E().visible == 1 and math.abs(E().x0 - (0.5 + (-0.18*math.cos(0.3) + (0.62 + math.sin(math.rad(20))*0.36*0.46/2)*math.sin(0.3))/((0.62 + math.sin(math.rad(20))*0.36*0.46/2)*math.cos(0.3) + 0.18*math.sin(0.3))*0.8)) < 1e-3 and E().x0 > gauche, "tête tournée à gauche : le compteur part à droite"); V.lacet = 0; V.derriere = true; image(); voir(E().visible == 0, "regard derrière : caché"); V.derriere = false; image(2)
maj("C"); image(); voir(E().page == 6, "page AFFICHAGE"); appui("pDPAD_DOWN")
do -- styles de carte et dispositions
    local vus, d = {}, {}; voir(E().style == 2 and E().dispo == 2, "au départ : style de la carte du jeu, carte à gauche")
    for _ = 1, 4 do appui("pDPAD_RIGHT"); vus[E().style] = true end; appui("pDPAD_LEFT"); voir(E().style == 0, "vers la gauche aussi, Satellite est sauté"); for _ = 1, 2 do appui("pDPAD_RIGHT") end; appui("pDPAD_DOWN"); for _ = 1, 4 do appui("pDPAD_RIGHT"); d[E().dispo] = true end; appui("pDPAD_LEFT")
    voir(vus[0] and not vus[1] and vus[2] and vus[3] and vus[4] and d[0] and d[1] and d[2] and d[3], "4 styles, sans Satellite, et 4 dispositions"); voir(garde.reglages.style == 4 and garde.reglages.dispo == 2 and string.find(recu["cockpit.liste"].rangs, "Vue 3D") ~= nil, "style et disposition gardés")
    appui("pDPAD_DOWN"); local r0 = E().relief; appui("pDPAD_RIGHT"); voir(E().relief == r0, "Vue 3D : toujours en relief"); for _ = 1, 2 do appui("pDPAD_UP") end; appui("pDPAD_LEFT"); for _ = 1, 2 do appui("pDPAD_DOWN") end; appui("pDPAD_RIGHT"); voir(E().relief ~= r0, "les autres styles : relief ou vue du dessus"); appui("pDPAD_LEFT"); appui("pDPAD_DOWN")
    -- l'icône de position : la flèche, 10 autres, et la voiture du moment seulement si son modèle est connu
    local function rang(i) return string.split(string.split(recu["cockpit.liste"].rangs, "\n")[i], "\t") end
    voir(rang(5)[1] == "Icône de position" and rang(5)[4] == "1" and E().curseur == 0 and E().sel == 4, "icône de position : la flèche au départ"); local c = {}; for _ = 1, 9 do appui("pDPAD_RIGHT"); c[E().curseur] = rang(5)[3] end
    local bon = true; for i = 1, 10 do bon = bon and (c[i] ~= nil) == (i ~= 8) end; voir(bon and c[1] == "‹  Flèche 3D  ›" and c[10] == "‹  Formule 1  ›" and rang(5)[4] == "11" and garde.reglages.icone == 10, "9 icônes, sans la moto, montrées dans la liste, gardées sans A")
    appui("pDPAD_RIGHT"); voir(E().curseur == 0, "modèle inconnu : pas d'icône à lui, on revient à la flèche"); appui("pDPAD_DOWN")
    voir(E().tableau == nil and E().roue == nil and string.find(recu["cockpit.liste"].rangs, "Style du compteur", 1, true) == nil, "plus de choix de style : il n'y a que Sport"); for _ = 1, 4 do appui("pDPAD_DOWN") end
end
for _ = 1, 14 do appui("pDPAD_DOWN") end; image(30); voir(#string.split(recu["cockpit.liste"].rangs, "\n") == 11 and not string.find(recu["cockpit.liste"].rangs, "Compteur :", 1, true) and E().sel == 10, "AFFICHAGE : plus aucun réglage de place ou de forme du compteur")
voir(E().ouvert == 1 and E().grand == 0 and E().forme == 1 and E().suivi == 1, "dernière ligne : toujours ouvert dans le compteur"); maj("C"); image(40)
V.modele = "0xDA58F0E6EFC40711"; V.annee = 2021; image(40)
voir(E().forme == 6 and math.abs(E().ratio - 0.34) < 0.01 and #string.split(recu["cockpit.bord"].points, ";") > 10, "Animus : sa vraie forme, lue dans les fichiers du jeu, même réglée autrement avant")
voir(recu["cockpit.bord"].fini == 0 and recu["cockpit.bord"].trois == "", "Animus : écran d'origine, le mod ne dessine pas d'encadrement")
do -- l'icône de la voiture elle-même : proposée dans ce modèle seulement
    maj("C"); image(); while E().page ~= 6 do appui("pRB") end; while E().sel < 4 do appui("pDPAD_DOWN") end; appui("pDPAD_LEFT")
    local l = string.split(string.split(recu["cockpit.liste"].rangs, "\n")[5], "\t"); voir(E().curseur == 11 and E().voiture == "0xDA58F0E6EFC40711" and l[3] == "‹  " .. E().modele .. "  ›" and l[4] == "12", "Animus : son icône 3D, à son nom")
    maj("C"); V.modele = "0xA"; V.annee = 2020; image(40); voir(E().curseur == 0, "autre modèle sans icône : la flèche"); V.modele = "0xDA58F0E6EFC40711"; V.annee = 2021; image(40); voir(E().curseur == 11, "de retour dans l'Animus : son icône")
end
do -- la rue où l'on va tourner
    TXT[512] = "Rue 12"; TXT[513] = "Rue 1"; faux["PATH::GET_STREET_NAME_AT_COORD"] = function(x, _, _, b) buffer.writeu32(b, 0, if x == 12.5 then 512 else 513) end
    oreilles["cockpit.virage"]({x = 12.5, y = -40}); image(40); voir(E().rue == "Rue 1" and E().rueSuite == "Rue 12", "la rue du prochain virage est demandée au jeu"); oreilles["cockpit.virage"]({}); image(40); voir(E().rueSuite == "", "plus de virage : plus de rue")
end
do -- descendre et remonter
    local function accueil(k) for _ = 1, k do image(); if E().visible == 1 and E().page == 7 then return true end end return false end
    V.vit = 0; V.min = 0; faux["CLOCK::GET_CLOCK_HOURS"] = function() return V.min//60 % 24 end; faux["CLOCK::GET_CLOCK_MINUTES"] = function() return V.min % 60 end; for _ = 1, 60 do V.min += 1; image(60) end; local h = E().huile; print(string.format("après une heure du jeu : liquide %.0f, huile %.0f", E().eau, h)); V.dedans = false; image(40); V.dedans = true; voir(not accueil(120) and E().visible == 1 and h > 30 and E().huile >= h, "remonté, moteur resté allumé : pas d'écran d'accueil, l'huile n'a pas refroidi")
    V.dedans = false; image(40); V.moteur = false; V.dedans = true; image(40); V.moteur = true; voir(accueil(60), "moteur démarré : écran d'accueil"); image(300)
end
do -- liquide de refroidissement et huile : la météo du jeu décide du temps de chauffe
    local dehors, sante, tours, vit = 20, 1, V.tours, V.vit; V.vit = 0; V.tours = 800
    faux["MISC::_GET_WEATHER_TYPE_TEMPERATURE"] = function() return dehors end; faux["VEHICLE::GET_VEHICLE_ENGINE_HEALTH"] = function() return sante end
    V.min = 10*60; faux["CLOCK::GET_CLOCK_DAY_OF_MONTH"] = function() return 1 + V.min//1440 end
    faux["CLOCK::GET_CLOCK_MONTH"] = function() return 4 end; faux["CLOCK::GET_CLOCK_YEAR"] = function() return 2026 end
    local function froid(t) dehors = t; V.moteur = false; image(60); V.min += 120; image(60) end
    local function partir(m) V.dedans = false; V.loin = 100; image(120); V.min += m; V.loin = 0; V.dedans = true; image(40) end
    local function pres(x, y) return math.abs(x - y) < 1.5 end
    local function rouler(m) for _ = 1, m do V.min += 1; image(120) end end -- m minutes du jeu, 2 secondes réelles chacune : mesuré en jeu
    local function chauffe() V.moteur = true; image(40); local k = 0; while (E().eau or 0) < 90 and k < 600 do rouler(1); k += 1 end return k end
    froid(30); voir(math.abs(E().eau - 30) < 0.5 and math.abs(E().huile - 30) < 0.5, "moteur froid : liquide et huile à la température dehors")
    local chaud = chauffe(); voir(E().huile > 40 and E().huile < 85, "l'huile chauffe après le liquide"); froid(-10); local gele = chauffe(); froid(20); V.moteur = true; image(60*60); voir(math.abs(E().eau - 20) < 1, "l'heure du jeu ne bouge pas : il ne chauffe pas"); rouler(30); voir(pres(E().eau, 55), "une demi-heure de conduite : à mi-chemin"); rouler(30); print(string.format("de dehors à 90° : %d min du jeu par 30°, %d par -10°", chaud, gele))
    voir(E().eau > 89 and chaud >= 59 and chaud <= 61, "1 heure de conduite : 90°"); voir(gele > 80 and gele < 90, "par temps froid, le moteur met plus de temps à atteindre 90°"); rouler(2)
    image(60*150); voir(math.abs(E().eau - 90) < 0.5 and math.abs(E().huile - 90) < 3, "ensuite le thermostat tient 90°, l'huile l'a rejoint"); V.tours = 7000; image(60*90); voir(E().huile > 115 and E().eau < 100, "à fond : l'huile monte bien plus que le liquide")
    V.tours = 800; sante = 0.65; image(60*90); local peu = E().eau; sante = 0.3; image(60*90); voir(peu >= 95 and peu < E().eau and E().eau <= 100, "moteur abîmé : le liquide monte entre 95 et 100°"); sante = 0.02; image(60*90); voir(E().eau > 110, "près de casser : dans le rouge"); sante = 1; image(60*120); voir(math.abs(E().eau - 90) < 1, "réparé : retour à 90°")
    -- La chaleur est gardée par voiture, avec l'heure du jeu : seul un moteur éteint refroidit, en 2 heures.
    local e0, h0 = E().eau, E().huile; partir(600); voir(math.abs(E().eau - e0) < 0.2 and math.abs(E().huile - h0) < 0.2, "parti 10 heures moteur allumé, puis revenu : rien n'a baissé")
    image(60*120); dehors = 20; V.moteur = false; image(60*60); voir(pres(E().eau, 90), "moteur éteint, l'heure du jeu ne bouge pas : la température non plus"); V.min += 60; image(60); voir(pres(E().eau, 20 + 70/4) and pres(E().huile, 20 + 70/4), "1 heure du jeu : bien refroidi, pas encore froid")
    V.moteur = true; image(60); local e = E().eau; voir(e > 36 and e < 42, "redémarré : il repart de là, pas de zéro"); V.moteur = false; image(40); V.dedans = false; image(40); V.dedans = true; image(40); voir(E().eau > 36 and E().eau < 42, "descendu et remonté : pareil")
    V.moteur = true; image(60*200); V.min = 1440 + 23*60 + 50; image(60); V.moteur = false; image(40); partir(30); voir(pres(E().eau, 20 + 70*0.5625), "minuit passé, 30 minutes plus tard : bien 30 minutes"); partir(90); voir(pres(E().eau, 20) and pres(E().huile, 20), "2 heures après l'arrêt : température dehors")
    local avant, an = V.modele, V.annee; V.modele = "0xNEUVE"; V.annee = 2020; V.moteur = true; image(60); voir(E().eau < 25 and E().huile < 25, "première fois dans une voiture, même moteur allumé : elle part froide"); rouler(60); local chaude = E().eau; voir(chaude > 50, "elle chauffe")
    V.modele = avant; V.annee = an; V.marque = 2; image(60); V.marque = 1; image(60*200); V.modele = "0xNEUVE"; V.annee = 2020; image(40); voir(E().eau >= chaude - 0.5 and E().eau < chaude + 3, "changer de voiture et y revenir : chacune garde sa température"); V.modele = avant; V.annee = an; image(60); faux["VEHICLE::GET_VEHICLE_ENGINE_HEALTH"] = nil; faux["MISC::_GET_WEATHER_TYPE_TEMPERATURE"] = nil
    V.moteur = true; V.tours = tours; V.vit = vit; image(300)
end
do -- le HUD est fixe à l'écran
    image(60); local x, y = E().x0, E().y0; r3(); image(60); voir(math.abs(E().x0 - x) < 1e-6 and math.abs(E().y0 - y) < 1e-6, "première personne : ouvrir ne déplace pas le compteur"); r3(); V.vue = false; image(5); r3(); image(100)
    local x0, y0 = E().x0, E().y0; V.lacet = 0.4; V.vit = 20; for _ = 1, 20 do V.oy += 0.4; image() end; voir(E().visible == 1 and math.abs(E().x0 - x0) < 1e-9 and math.abs(E().y0 - y0) < 1e-9, "HUD : fixe quand la tête et la voiture bougent"); V.lacet = 0; V.vit = 0; V.oy = 0; r3(); V.vue = true; image(100)
end
do -- ancrage : à l'arrêt, puis à 72 km/h avec une image d'écart entre la voiture calculée et la caméra
    V.vit = 0; image(60); local fixe = {}; for i = 0, 3 do fixe[i*2+1], fixe[i*2+2] = E()["x" .. i], E()["y" .. i] end
    local function pire() local m = 0; for i = 0, 3 do m = math.max(m, math.abs(E()["x" .. i] - fixe[i*2+1]), math.abs(E()["y" .. i] - fixe[i*2+2])) end return m end
    V.vit = 20; V.avance = 0.8; V.oy += 0.8; image() -- départ instantané, impossible en vrai : cette image ne compte pas
    local m = 0; for _ = 1, 90 do V.oy += 0.8; image(); m = math.max(m, pire()) end
    voir(E().visible == 1 and m < 1e-4, "72 km/h, une image d'écart : le cockpit ne quitte pas le compteur")
    V.os = false; for _ = 1, 150 do V.oy += 0.8; image() end; voir(E().visible == 1 and pire() < 1e-4, "sans la voiture dessinée : la voiture calculée une image plus tôt")
    V.os = "faux"; for _ = 1, 150 do V.oy += 0.8; image() end; voir(E().visible == 1 and pire() < 1e-4, "voiture dessinée aberrante : ignorée")
    V.os = true; V.avance = 0; V.oy = 0; V.vit = 0; image(60)
    -- Dans l'écran du véhicule. Ce faux jeu suit le vrai : son tableau de bord commun passe avant tout, ne se débranche que si aucun écran vivant n'est
    -- branché, un écran débranché meurt et le jeu reprend la voiture, sauf si on le redemande tout de suite ; et « sansJeu » cache toute image.
    local J = {commun = true, val = 0, meurt = false, cache = false, sourd = false}
    faux["0x0966BC4A9F574FC6"] = function() return 323867400 end; faux["0x1C97BB4B57671734"] = function() return 32767 end
    faux["0x8322B5196D98C143"] = function(_, _, id) J.val = id end; faux["0x86F7B27E53A30C34"] = function(_, v) J.cache = v end
    faux["0x6CEAB8DEDA79634D"] = function() if J.val == 32767 or J.sourd then return end; J.commun = false; J.meurt = true end
    faux["0x1490BD4CB4A1F498"] = function(_, noms, _, l, h, nb, p, q) if nb == 1 and p == false and q == false and buffer.readi32(noms, 0x10) == 4 and buffer.readi32(noms, 0x28) == 323867400 and buffer.readi32(l, 0x10) == 4 and buffer.readi32(l, 0x28) == -1 and buffer.readi32(h, 0x28) == -1 then J.meurt = false end end
    local function aNous() return not J.commun and not J.cache and J.val == 32767 end
    local function rendu(k) for _ = 1, k or 1 do image(); if J.meurt then J.meurt = false; J.commun = true; J.val = 0 end; oreilles["cockpit.ecran"]({etat = if aNous() then 2 elseif J.val == 32767 then 1 else 0}) end end
    oreilles["cockpit.ecran"] = oreilles["cockpit.ecran"] or function() end
    oreilles["cockpit.texture"]({cle = "0xABC", nom = 77}); image(); voir(E().visible == 1, "tant que le jeu n'a pas lâché son compteur, le nôtre est posé dessus"); rendu(60)
    voir(aNous(), "le compteur d'origine est débranché, le nôtre est à sa place"); voir(E().visible == 0 and E().ecran == 1 and E().numero == 32767, "plus rien n'est posé par-dessus")
    local d, ordre = vu("0x9F47B86CD5A28148"), {}
    for _, a in appels do if a[1] == "0xD72A98A81AAF321E" then ordre[#ordre+1] = a[2] elseif a[1] == "0x9F47B86CD5A28148" then ordre[#ordre+1] = "image" end end
    voir(d[2] == "0xABC" and d[3] == 77 and math.abs(d[5] - 0.163) < 0.01 and math.abs(d[7] - 0.324) < 0.01 and table.concat(ordre, " ") == "32767 image image 0", "dessiné dans l'écran du compteur, puis l'écran du joueur est rétabli"); voir(vu("0x6CEAB8DEDA79634D") == nil and vu("0x8322B5196D98C143") == nil, "une fois en place, on n'y touche plus")
    V.vue = false; rendu(5); r3(); rendu(30); voir(E().visible == 1 and vu("0x9F47B86CD5A28148") ~= nil, "HAUT + TRIANGLE en vue normale : la version agrandie s'ajoute"); r3(); V.vue = true; rendu(40); voir(E().visible == 0, "refermé : il ne reste que le vrai compteur")
    local tient = true; r3(); for _ = 1, 6 do rendu(20); tient = tient and aNous(); appui("pRB") end; appui("pDPAD_DOWN"); appui("pDPAD_RIGHT"); rendu(20); tient = tient and aNous(); r3(); rendu(60); voir(tient and aNous() and E().visible == 0 and garde.reglages.ecran == nil, "il reste remplacé sur tous les onglets, et après HAUT + TRIANGLE sans rien valider")
    J.commun = true; rendu(2); voir(E().visible == 1, "le jeu reprend son compteur : le nôtre revient tout de suite par-dessus"); rendu(60); voir(aNous() and E().visible == 0, "puis il reprend la place")
    V.dedans = false; rendu(90); voir(aNous() and vu("0x9F47B86CD5A28148") ~= nil and E().visible == 0 and E().ecran == 1, "descendu, moteur allumé : notre compteur reste allumé dans la voiture"); voir(vu("VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE") == nil and bloques() == 0, "mais le mod ne touche plus au moteur ni aux boutons")
    V.dedans = true; rendu(60); voir(aNous() and E().visible == 0 and E().page ~= 7, "remonté : toujours le nôtre, sans écran d'accueil")
    do -- le message « Problème moteur »
        local sante = 1; faux["VEHICLE::GET_VEHICLE_ENGINE_HEALTH"] = function() return sante end; V.dedans = true; rendu(90); voir(E().defaut == 0, "moteur neuf : pas de message")
        local function haut(b) bas.pDPAD_UP = true; rendu(3); bas[b] = true; rendu(2); local c = coupe(0x264C5A8E); bas[b] = nil; rendu(); bas.pDPAD_UP = nil; rendu(2); return c end
        sante = 0.5; rendu(60); voir(E().defaut == 1 and E().ouvert == 0, "moteur abîmé : le message apparaît, cockpit fermé"); appui("pB"); voir(E().defaut == 1 and not coupe(0x264C5A8E), "ROND seul reste au jeu")
        voir(haut("pB") and E().defaut == 0 and E().ouvert == 0, "HAUT + ROND : fermé, sans que le jeu voie ROND"); sante = 0.4; rendu(200); voir(E().defaut == 0 and E().panne == 1, "il ne revient pas, le voyant reste orange")
        sante = 1; rendu(60); sante = 0.5; rendu(60); voir(E().defaut == 1, "réparé puis abîmé : il revient"); r3(); rendu(30); voir(E().ouvert == 1, "cockpit ouvert"); appui("pB"); voir(E().defaut == 0 and E().ouvert == 1, "cockpit ouvert : ROND suffit"); r3()
        sante = 0; rendu(60); voir(E().defaut == 2, "moteur hors service : nouveau message"); r3(); rendu(30); local p = E().page; appui("pA"); voir(E().defaut == 0 and E().page == p, "A le ferme aussi"); r3(); faux["VEHICLE::GET_VEHICLE_ENGINE_HEALTH"] = nil; rendu(60)
    end
    V.dedans = false; rendu(40); V.moteur = false; rendu(60); voir(J.commun and vu("0x9F47B86CD5A28148") == nil, "moteur coupé : il s'éteint"); do -- vue de dehors : la voiture qui porte notre écran garde ses détails, et le jeu la reprend ensuite
        local hd, det; faux["VEHICLE::SET_FORCE_HD_VEHICLE"] = function(_, b) hd = b end; faux["STREAMING::OVERRIDE_LODSCALE_THIS_FRAME"] = function(m) det = m end; V.moteur = true; rendu(120)
        voir(aNous() and hd == true and det == 1, "moteur rallumé de dehors : il se rallume, la voiture reste détaillée"); V.moteur = false; rendu(60); det = nil; rendu(5); voir(hd == false and det == nil, "moteur coupé : ses détails sont rendus au jeu"); V.moteur = true; rendu(150); voir(aNous() and hd == true, "rallumé : de nouveau détaillée")
        V.loin = 9; rendu(60); voir(hd == true and det == 4, "à 9 mètres : détaillée, habitacle compris"); V.loin = 12; rendu(60); det = nil; rendu(5); voir(hd == false and det == nil, "à 12 mètres : le jeu reprend sa version simplifiée"); V.loin = 0; rendu(60); voir(aNous() and hd == true and det == 1, "revenu tout près : détaillée"); V.dedans = true; rendu(60); det = nil; rendu(5); voir(det == nil, "au volant : le décor garde ses réglages"); V.dedans = false; rendu(60)
        faux["VEHICLE::SET_FORCE_HD_VEHICLE"] = nil; faux["STREAMING::OVERRIDE_LODSCALE_THIS_FRAME"] = nil
    end
    do -- voyant moteur et essence, avec les vraies réponses du jeu : santé de 1 (neuf) à 0, « peut rouler » faux quand le moteur est mort
        local sante, roule = 1, true; faux["VEHICLE::GET_VEHICLE_ENGINE_HEALTH"] = function() return sante end; faux["VEHICLE::IS_VEHICLE_DRIVEABLE"] = function(_, m) return not m or roule end
        faux["VEHICLE::_GET_VEHICLE_PETROL_CAPACITY_AND_LEVEL"] = function(_, x, y) buffer.writef32(x, 0, 60); buffer.writef32(y, 0, 15) end
        V.dedans = true; rendu(90); voir(E().panne == 0 and math.abs(E().essence - 0.25) < 1e-4, "essence : 15 litres sur 60, la jauge est au quart ; voyant moteur éteint")
        sante = 0.6; rendu(60); voir(E().panne == 1, "moteur abîmé : voyant orange"); V.moteur = false; rendu(60); voir(E().panne == 1 and J.commun, "abîmé mais seulement coupé : orange, l'écran s'éteint")
        sante = 0.2; roule = false; rendu(120); local d = vu("0x9F47B86CD5A28148"); voir(E().panne == 2 and aNous() and d ~= nil, "moteur mort : voyant rouge, et l'écran reste allumé pour le conducteur")
        V.dedans = false; rendu(60); voir(J.commun and vu("0x9F47B86CD5A28148") == nil, "moteur mort, descendu : l'écran s'éteint"); V.dedans = true; sante = 1; roule = true; V.moteur = true; rendu(300); voir(E().panne == 0 and aNous(), "réparé : voyant éteint")
    end
    local function partir() V.loin = 100; V.dedans = false; rendu(70); V.loin = 0 end; partir(); voir(J.commun and vu("0x9F47B86CD5A28148") == nil and E().ecran == nil, "parti loin : on ne dessine plus rien"); V.dedans = true; rendu(120); voir(aNous() and E().visible == 0, "revenu : le nôtre aussi")
    partir(); J.sourd = true; V.dedans = true; rendu(900); voir(E().visible == 1 and vu("0x9F47B86CD5A28148") == nil and vu("0x8322B5196D98C143") == nil, "le jeu ne lâche jamais son compteur : on arrête d'essayer, le nôtre reste par-dessus, jamais rien"); J.sourd = false
    partir(); V.dedans = true; faux["0x0966BC4A9F574FC6"] = function() return 0 end; rendu(60); voir(E().visible == 1 and vu("0x9F47B86CD5A28148") == nil, "voiture sans écran : par-dessus"); faux["0x0966BC4A9F574FC6"] = function() return 323867400 end; rendu(120); voir(E().visible == 0, "écran retrouvé : à sa place")
    oreilles["cockpit.texture"]({cle = ""}); image(2); voir(E().visible == 1 and vu("0x8322B5196D98C143") == nil and vu("0x9F47B86CD5A28148") == nil, "texture refusée : retour par-dessus, on ne peint plus mais on ne débranche pas encore")
    local fois = 0; for _ = 1, 60 do rendu(); if vu("0x8322B5196D98C143") then fois += 1 end end; voir(fois == 1 and J.commun, "un peu plus tard, le jeu retrouve son compteur")
end
do -- voiture sans écran à remplacer : un écran 3D, taillé au compteur et accroché à la voiture
    local O = {nes = 0, vivants = {}, combien = 0, attente = {}, val = {}, pose = nil, lent = 5, degres = false, refuse = false, muet = false}
    local AUTO, C = nil, {x = -0.400, y = 0.597, z = 0.480, l = 0.275, r = 0.390, i = math.rad(20.6)}
    local avantCree, avantCoords, avantCode, avantBranche = faux["0x1C97BB4B57671734"], faux["ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS"], faux["0x0966BC4A9F574FC6"], faux["0x8322B5196D98C143"]
    local tailles = {}; faux["0x1C97BB4B57671734"] = function(l, h) table.insert(tailles, l .. "x" .. h); return if l > 1024 then -1 else 32766 end -- un jeu qui refuse le grand écran
    local avantCam, avantVoir = faux["CAMERA::GET_FINAL_RENDERED_CAM_COORD"], faux["GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD"] -- les yeux relevés en jeu dans cette voiture
    faux["CAMERA::GET_FINAL_RENDERED_CAM_COORD"] = function() return -0.4, 0.05 + V.oy, 0.7 end; faux["GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD"] = function(x, y, z, a, b) return avantVoir(x, y + 0.15, z, a, b) end
    faux["0x0966BC4A9F574FC6"] = function(h) return if O.vivants[h] then 0x9C39CDB6 else 323867400 end
    faux["VISE::_CREATE_OBJECT_TRACKED"] = function(m, x, y, z, bouge) if O.refuse then return 0 end; assert(m == "0x8088EF0DD53AA09D" and z < -2 and bouge == false); O.nes += 1; O.attente[O.nes] = O.lent; return O.nes end
    faux["VISE::_CREATE_RESULT"] = function(d) local a = O.attente[d]; if not a then return 0, nil end; if a > 0 then O.attente[d] = a - 1; return 1, nil end; local h = "plaque" .. d; if O.vivants[h] == nil then O.vivants[h] = true; O.combien += 1 end; return 2, h end
    faux["VISE::_CREATE_RELEASE"] = function(d) O.attente[d] = nil; return true end
    faux["OBJECT::DELETE_OBJECT"] = function(b) local h = string.gsub(buffer.tostring(b), "%z+$", ""); assert(O.vivants[h], "objet déjà supprimé"); O.vivants[h] = false; O.combien -= 1; O.val[h] = nil end
    faux["ENTITY::DOES_ENTITY_EXIST"] = function(h) return string.sub(h, 1, 6) ~= "plaque" or O.vivants[h] == true end
    faux["ENTITY::SET_ENTITY_COLLISION"] = function(h, a) if string.sub(h, 1, 6) == "plaque" then O.dur = a end end
    faux["OBJECT::_SET_OBJECT_SCALE"] = function(_, e) O.echelle = e end
    faux["ENTITY::ATTACH_ENTITY_TO_ENTITY"] = function(h, a, os, x, y, z, rx, ry, rz, _, _, _, _, ordre) assert(O.vivants[h] and os == -1 and ordre == 2 and ry == 0 and rz == 0); AUTO = a; O.pose = {x, y, z, if O.degres then math.rad(rx) else rx} end
    faux["ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS"] = function(h, x, y, z) if not O.vivants[h] then return avantCoords(h, x, y, z) end; local p = O.pose; return p[1] + x, p[2] + y*math.cos(p[4]) - z*math.sin(p[4]) + V.oy + V.avance, p[3] + y*math.sin(p[4]) + z*math.cos(p[4]) end
    faux["0x8322B5196D98C143"] = function(h, _, id) O.val[h] = id end
    local function rendu(k) for _ = 1, k or 1 do image(); local v = 0; for h, vit in O.vivants do if vit and O.val[h] == 32766 then v = if O.muet then 1 else 2 end end; oreilles["cockpit.ecran"]({etat = v}) end end
    local function sortir() V.loin = 100; V.dedans = false; rendu(70); V.loin = 0; V.dedans = true end
    local function images() local c = 0; for _, a in appels do if a[1] == "0x9F47B86CD5A28148" then c += 1 end end return c end
    V.loin = 100; V.dedans = false; image(70); V.loin = 0; V.modele = "0x006FB8715D528CAE"; V.moteur = true; V.dedans = true; oreilles["cockpit.texture"]({cle = "0xABC", nom = 77})
    O.lent = 60; rendu(50); voir(E().visible == 1 and E().ecran == 1 and O.combien == 0, "écran 3D : en l'attendant, le compteur est posé par-dessus"); O.lent = 5; rendu(120)
    voir(O.nes == 1 and O.combien == 1 and O.dur == false and math.abs(O.echelle - C.l) < 1e-6 and AUTO == "auto1" .. V.annee, "une seule plaque, sans choc, de la largeur du compteur, accrochée à la voiture")
    do -- son haut, là où le script l'a posée, contre le haut du compteur
        local p = O.pose; local hx, hy, hz = p[1], p[2] - C.l*math.sin(p[4]), p[3] + C.l*math.cos(p[4]); local tx, ty, tz = C.x, C.y + C.l*C.r/2*math.sin(C.i), C.z + C.l*C.r/2*math.cos(C.i)
        local devant = -(hy - ty)*math.cos(C.i) + (hz - tz)*math.sin(C.i); local glisse = (hy - ty)*math.sin(C.i) + (hz - tz)*math.cos(C.i)
        voir(math.abs(hx - tx) < 1e-6 and math.abs(glisse) < 1e-6 and devant > 0.002 and devant < 0.045 and math.abs(p[4] + C.i) < 1e-6, "elle a l'inclinaison du compteur, son haut est au même endroit, juste devant l'ancien")
    end
    voir(E().visible == 0 and E().numero == 32766, "l'écran 3D se voit : plus rien n'est posé par-dessus")
    local d = vu("0x9F47B86CD5A28148"); voir(images() == 1 and d[2] == "0xABC" and math.abs(d[4] - 0.5) < 1e-6 and math.abs(d[5] - C.r/2) < 1e-3 and math.abs(d[6] - 1) < 1e-6 and math.abs(d[7] - C.r) < 1e-3, "l'image est aux proportions du compteur, le reste de la plaque reste transparent")
    voir(O.val["auto1" .. V.annee] == nil, "le compteur de la voiture n'est pas touché")
    V.vit = 30; V.avance = 0.5; rendu(60); voir(O.combien == 1 and E().visible == 0, "en roulant, elle reste"); V.vit = 0; V.avance = 0; rendu(5)
    local function teinte() local d = vu("0x9F47B86CD5A28148"); return d and d[9] end
    voir(teinte() == 255, "moteur allumé : l'écran est allumé"); V.moteur = false; rendu(60); voir(O.combien == 1 and teinte() == 0, "moteur coupé : l'écran 3D reste, noir"); V.moteur = true; rendu(120); voir(O.combien == 1 and O.nes == 1 and teinte() == 255 and E().visible == 0, "redémarré : il se rallume")
    V.dedans = false; rendu(90); voir(O.combien == 1 and teinte() == 255, "descendu, moteur allumé : on voit toujours l'écran 3D allumé"); V.moteur = false; rendu(30); voir(teinte() == 0, "moteur coupé : éteint"); V.moteur = true; V.dedans = true; rendu(60); voir(O.nes == 1 and O.combien == 1, "remonté : c'est toujours le même")
    sortir(); voir(O.combien == 0, "parti loin : l'écran 3D est retiré"); rendu(120); voir(O.combien == 1, "revenu : il est remis")
    sortir(); O.lent = 60; rendu(35); V.loin = 100; V.dedans = false; rendu(120); V.loin = 0; voir(O.combien == 0 and next(O.attente) == nil, "descendu avant qu'elle n'arrive : elle est supprimée dès son arrivée"); O.lent = 5
    for h in O.vivants do O.vivants[h] = nil end; V.dedans = true; rendu(120); local nes = O.nes; for h, vit in O.vivants do if vit then O.vivants[h] = false; O.combien -= 1 end end; rendu(120); voir(O.nes == nes + 1 and E().visible == 0, "le jeu la supprime : elle est refaite")
    for _ = 1, 12 do for h, vit in O.vivants do if vit then O.vivants[h] = false; O.combien -= 1 end end; rendu(30) end; voir(O.nes <= nes + 4 and E().visible == 1, "il la supprime sans cesse : on n'insiste pas, le compteur est posé par-dessus")
    sortir(); O.degres = true; rendu(120); voir(O.combien == 0 and E().visible == 1, "mal posée : retirée, le compteur est posé par-dessus"); nes = O.nes; rendu(120); voir(O.nes == nes, "et on n'essaie plus dans cette voiture"); O.degres = false
    sortir(); O.refuse = true; rendu(120); voir(O.combien == 0 and E().visible == 1, "VISE ne crée pas d'objet : le compteur est posé par-dessus"); O.refuse = false
    sortir(); O.muet = true; rendu(900); voir(O.combien == 0 and E().visible == 1, "elle ne s'allume pas : retirée, le compteur est posé par-dessus"); O.muet = false
    voir(recu["cockpit.bord"].fini == 1, "voiture sans écran : le mod dessine l'encadrement")
    sortir(); V.modele = "0x72D7BF7ED381CA0C"; rendu(120); do
        local b = recu["cockpit.bord"]; local t = string.split(b.trois, ","); local juste = #t == 10
        for i, v in t do local x = tonumber(v); juste = juste and x ~= nil and x > 0 and x < 1; t[i] = x :: any end
        voir(juste and b.fini == 1 and O.combien == 1 and t[1] < t[7] and t[7] < t[9] and t[9] < t[4] and t[8] < t[10], "Dominator GT : trois écrans, un par rond et un au milieu, sur une seule plaque")
    end; sortir(); V.modele = "0x006FB8715D528CAE"; rendu(120)
    sortir(); rendu(120); voir(O.combien == 1, "remonté : elle revient"); dech(); voir(O.combien == 0, "mod retiré : plus d'objet dans la voiture")
    V.loin = 100; V.dedans = false; image(70); V.loin = 0; V.modele = "0xDA58F0E6EFC40711"; V.dedans = true; oreilles["cockpit.texture"]({cle = ""}); oreilles["cockpit.ecran"]({etat = 0}); image(120)
    voir(table.concat(tailles, " ") == "1536x1536 1024x1024" and E().toile == 1024, "grand écran refusé : l'ancien prend sa place " .. table.concat(tailles, " ") .. " " .. tostring(E().toile))
    faux["0x1C97BB4B57671734"], faux["ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS"], faux["0x0966BC4A9F574FC6"], faux["0x8322B5196D98C143"] = avantCree, avantCoords, avantCode, avantBranche; faux["CAMERA::GET_FINAL_RENDERED_CAM_COORD"], faux["GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD"] = avantCam, avantVoir; faux["ENTITY::DOES_ENTITY_EXIST"] = function() return true end
end
do -- un long trajet : 1500 points loin de tout. VISE arrête le script si un seul texte dépasse 4096 caractères.
    local combien = 1500
    faux["PATH::_HAS_ROUTE_IN_GPS_SLOT"] = function(s) return s == 0 end; faux["PATH::_GET_ROUTE_LENGTH_IN_GPS_SLOT"] = function() return 9000 end; faux["PATH::_GET_POINTS_COUNT_OF_ROUTE_IN_GPS_SLOT"] = function() return combien end
    faux["PATH::_GET_POINT_OF_ROUTE_IN_GPS_SLOT"] = function(_, i, p) local k = buffer.readi32(i, 0); assert(k >= 0 and k < combien); buffer.writef32(p, 0, -12000.5 - k); buffer.writef32(p, 4, -11000.5); return true end
    local function trajet() image(70); return string.split(recu["cockpit.route"].points, ";") end
    local t = trajet(); voir(#t == 200 and t[1] == "-12000.5,-11000.5" and t[2] == "-12001.5,-11000.5" and t[200] == "-13499.5,-11000.5", "long trajet : il tient dans un message, précis près de la voiture, jusqu'à la destination")
    combien = 1497; local u, memes = trajet(), 0; voir(#u <= 200 and u[#u] == "-13496.5,-11000.5" and #u > 190, "trois points plus loin : toujours jusqu'à la destination")
    faux["PATH::_GET_POINT_OF_ROUTE_IN_GPS_SLOT"] = function(_, i, p) local k = buffer.readi32(i, 0) + 1500 - combien; buffer.writef32(p, 0, -12000.5 - k); buffer.writef32(p, 4, -11000.5); return true end
    u = trajet(); memes = 0; for i = 101, #u do if table.find(t, u[i]) then memes += 1 end end; voir(memes == #u - 100, "en avançant, les points lointains restent les mêmes : le tracé et l'annonce ne sautent plus")
    combien = 201; t = trajet(); voir(#t <= 200 and t[#t] == "-13499.5,-11000.5", "trajet juste au-dessus de la limite : la destination y est"); combien = 3; t = trajet(); voir(#t == 3 and t[3] == "-13499.5,-11000.5", "trajet court : tous ses points")
    faux["PATH::_HAS_ROUTE_IN_GPS_SLOT"] = nil; voir(trajet()[1] == "", "plus de destination : plus de trajet")
end
do -- beaucoup de contacts : la liste aussi doit tenir dans un message
    if E().ouvert == 0 then maj("C") end; for _ = 1, 5 do if E().page ~= 2 then maj("RIGHT") end end; local l = {}; for i = 1, 250 do local c = 0x5000 + i; TXT[c] = string.format("Une personne au nom assez long %03d", i); l[i] = string.format("%d:%08X", i, c) end
    ecoute({codes = table.concat(l, " ")}); image(100); local r = string.split(recu["cockpit.liste"].rangs, "\n"); voir(#r > 60 and #r < 250, "250 contacts : la liste est raccourcie, le mod continue"); for _ = 1, 260 do appui("pDPAD_DOWN") end; voir(E().sel < #r, "et on ne choisit pas une ligne absente")
end
V.moteur = true; for _ = 1, 120 do V.min += 1; image(2) end; V.vit = 20; V.tours = 2000; image(60*31); maj("1"); image(20); local dure = V.r2 ~= nil; table.clear(appels); dech(); voir(dure and V.r2 == nil, "mod retiré : R2 redevient normale")
do -- jeu relancé : la température est restée dans le fichier de réglages
    local c = garde.chaleurs[V.modele]; voir(type(c) == "table" and c.eau > 60 and c.marche == true, "jeu quitté moteur allumé : la température est gardée"); local eau = c.eau
    recu = {}; V.vit = 0; V.tours = 800; V.dedans = true; V.moteur = false; faux["MISC::_GET_WEATHER_TYPE_TEMPERATURE"] = function() return 20 end; SCRIPT(vise); image(60); voir(math.abs(E().eau - eau) < 1.5, "jeu relancé, même heure : elle n'est pas remise à zéro")
    V.min += 60; image(60); voir(math.abs(E().eau - (20 + (eau - 20)/4)) < 1.5, "une heure du jeu plus tard : elle a baissé"); dech()
end
do -- première installation : les réglages de Jeff
    garde.reglages = nil; recu = {}; V.vue = false; V.vit = 0; V.dedans = true; V.moteur = true; SCRIPT(vise); image(60); oreilles["cockpit.reglages"]({ligne = 0, sens = 0}); local v = recu["cockpit.reglages.etat"].valeurs
    voir(v == "6;3;3;1;1;0;0;0;4;1;50;0;1;2;2;1;0;0;70;3", "réglages par défaut : " .. v); dech()
end
do -- anciens réglages : la carte passe à gauche une seule fois, Satellite et Moto s'en vont
    garde.reglages = {dispo = 2, style = 2, icone = 8, echelle = 65}; recu = {}; V.vue = false; V.vit = 0; V.dedans = true; V.moteur = true; SCRIPT(vise); image(60); voir(E().dispo == 2 and E().style == 2 and E().curseur == 0, "anciens réglages : carte à gauche, plus de satellite ni de moto"); dech()
    garde.reglages = {dispo = 2, gauche = true}; recu = {}; SCRIPT(vise); image(60); voir(E().dispo == 1, "son choix d'après est respecté"); dech()
end
do -- première installation : le HUD est là, à 80 %, et le démarrage du moteur y montre la marque
    garde.reglages = nil; recu = {}; V.vue = false; V.vit = 0; V.dedans = true; V.moteur = false; SCRIPT(vise); image(30); voir(E().visible == 0, "moteur coupé : pas de HUD")
    V.moteur = true; image(30); local e = E(); voir(e.grand == 1 and e.visible == 1 and math.abs(e.large - 0.385) < 1e-6, "première installation : HUD affiché, à 70 %"); voir(e.page == 7 and e.marque ~= "" and e.avance > 0 and e.avance < 0.5, "moteur démarré : la marque s'affiche sur le HUD")
    image(300); voir(E().page ~= 7 and E().grand == 1, "puis le HUD normal"); V.dedans = false; image(40); V.dedans = true; for _ = 1, 120 do image(); voir(E().page ~= 7, "remonté, moteur allumé : pas d'animation") end
    V.vue = true; image(60); r3(); while E().page ~= 6 do appui("pRB") end; while E().sel < 8 do appui("pDPAD_DOWN") end; appui("pDPAD_RIGHT"); r3(); V.vue = false; image(120); voir(E().visible == 0, "HUD masqué"); V.moteur = false; image(20); V.moteur = true; image(400); r3(); image(5); voir(E().visible == 1 and E().page ~= 7, "ouvert longtemps après le démarrage : pas d'animation en retard"); r3()
end
do -- INFOS OBD, alertes, clignotants, révision, onglet AUDIO
    V.dedans = true; V.moteur = true; V.vit = 0; V.pied = 0; V.vue = false; garde.reglages.hud = true; image(400)
    if E().ouvert == 0 then r3() end; image(60); while E().page ~= 4 do appui("pRB") end
    voir(E().sel == 0 and E().marche == 1 and E().muet == 0 and E().defaut == 0, "INFOS OBD : moteur allumé, rien à signaler, le son de portière est au jeu")
    -- Une voiture de 60 litres qui brûle 10 L aux 100 km, à 20 m/s.
    local niveau = 40; faux["VEHICLE::_GET_VEHICLE_PETROL_CAPACITY_AND_LEVEL"] = function(_, a, b) buffer.writef32(a, 0, 60); buffer.writef32(b, 0, niveau) end
    for _, c in garde.carnets do c.l = 0; c.km = 0 end; image(60)
    V.vit = 20; for _ = 1, 60*40 do niveau -= 20/60/1000*0.1; image() end; local e = E()
    voir(math.abs(e.conso - 5) < 0.5 and math.abs(e.moyenne - 5) < 0.5 and math.abs(e.portee - niveau*10) < niveau, "10 L/100 km partis du réservoir : 5 affichés, instantanée et moyenne ; l'autonomie reste la vraie")
    local l0 = e.moyenne; niveau = 60; image(120); voir(math.abs(E().moyenne - l0) < 0.6 and E().conso >= 0 and E().portee > 500, "faire le plein n'est pas compté, l'autonomie remonte"); V.vit = 0; image(300); voir(E().conso == -1, "à l'arrêt : pas de L/100 km")
    appui("pDPAD_RIGHT"); voir(E().moyen == 1 and garde.reglages.moyen == true and E().sel == 0, "flèche sur la consommation : moyenne"); appui("pDPAD_LEFT"); voir(E().moyen == 0, "puis instantanée")
    appui("pDPAD_UP"); voir(E().sel == 11, "les 12 lignes tournent en rond"); appui("pDPAD_RIGHT"); voir(E().muet == 1 and garde.reglages.sonPorte == false, "Son portière : NON"); V.dedans = false; image(40); voir(E().muet == 1, "et ça reste coupé hors de la voiture"); V.dedans = true; image(400); if E().ouvert == 0 then r3() end; image(30); while E().page ~= 4 do appui("pRB") end; while E().sel ~= 11 do appui("pDPAD_DOWN") end; appui("pDPAD_LEFT"); voir(E().muet == 0, "OUI : rendu au jeu")
    appui("pDPAD_DOWN"); appui("pDPAD_DOWN"); appui("pDPAD_RIGHT"); voir(E().sel == 7, "ailleurs, la flèche change de colonne"); appui("pDPAD_UP")
    -- La révision : due après 2000 km, faite en tenant CARRÉ.
    voir(E().sel == 6 and E().revision > 1900 and E().raz == -1, "Révisions : pas encore due"); V.vit = 1e6; image(130); V.vit = 0; image(40); voir(E().revision == 0, "2000 km plus loin : à faire"); local k0 = E().km
    bas.pX = true; image(500); voir(E().revision == 0, "CARRÉ seul : rien"); bas.pX = nil; image(2); appui("pA"); voir(E().raz == 8 and E().razrev == 1, "A sur Révisions : le compte à rebours s'affiche"); bas.pX = true; image(485); voir(E().raz == 0 and E().revision == 2000 and E().km == k0, "8 secondes : révision faite, les km ne bougent pas"); bas.pX = nil; image(200)
    -- Pneu et phare : un message chacun, fermé par le joueur, de retour si un autre casse.
    local creve, casse = {}, false; faux["VEHICLE::IS_VEHICLE_TYRE_BURST"] = function(_, r) return creve[r] == true end; faux["VEHICLE::GET_IS_RIGHT_VEHICLE_HEADLIGHT_DAMAGED"] = function() return casse end
    creve[4] = true; casse = true; image(40); voir(E().pneus == 4 and E().feux == 2 and E().defaut == 3, "pneu arrière gauche crevé : message, avant celui du phare"); appui("pB"); voir(E().defaut == 4 and E().pneus == 4, "fermé : celui du phare suit"); appui("pB"); voir(E().defaut == 0 and E().feux == 2, "fermé aussi, l'état reste dans INFOS OBD")
    creve[1] = true; image(40); voir(E().defaut == 3 and E().pneus == 6, "un autre pneu : le message revient"); creve = {}; casse = false; image(40); voir(E().defaut == 0 and E().pneus == 0 and E().feux == 0, "réparé"); creve[4] = true; image(40); voir(E().defaut == 3, "de nouveau crevé : de nouveau dit"); creve = {}; image(40)
    -- Clignotants : la lampe du jeu bat ou reste fixe, le témoin bat pareil.
    local avant, quel = faux["VEHICLE::_GET_LIGHTS_STATE"], nil; faux["VEHICLE::_GET_LIGHTS_STATE"] = function(_, c) return c == quel end
    local function eclats(k) local c, x, faux2 = 0, 0, false; for _ = 1, k do image(); if E().clign ~= x then c += 1; x = E().clign end; faux2 = faux2 or E().clign == 3 end; return c, faux2 end
    voir(eclats(120) == 0, "pas de clignotant : témoins éteints"); quel = 0xE91D4563; image(8); voir(E().clign == 1, "à gauche"); local c, deux = eclats(120); voir(c >= 4 and c <= 8 and not deux, "il bat, d'un seul côté"); quel = 0xF9C8D7FC; image(50); eclats(10); local d = false; for _ = 1, 60 do image(); d = d or E().clign == 2 end; voir(d and E().clign ~= 1, "à droite"); quel = nil; image(60); voir(E().clign == 0, "éteint"); faux["VEHICLE::_GET_LIGHTS_STATE"] = avant
    -- AUDIO : ce que Subwoofer++ répond, et les demandes qu'il reçoit.
    appui("pRB"); image(70); voir(E().page == 5 and recu["cockpit.liste"].rangs == "" and string.find(E().media, "pas installé") ~= nil, "AUDIO sans Subwoofer++ : il le dit")
    local rep = {la = 0, general = 80, booster = 120, profil = "Club", interieur = 6, eq = "0,3,-2,0,0,0,0", spectre = ""}; local function sub(k) for _ = 1, k do oreilles["mtx.audio"](rep); image() end end
    local avant2, an2 = V.modele, V.annee; V.annee = 2021
    for _, x in {{"0xDA58F0E6EFC40711", "Installe un caisson dans cette voiture pour régler le son", "coffre fermé : installe un caisson"}, {"0xPICKUP", "Indisponible", "voiture sans place pour un caisson : indisponible"}} do V.marque = 2; sub(40); V.marque = 1; V.modele = x[1]; sub(70); if E().ouvert == 0 then r3(); sub(70) end; voir(E().page == 5 and E().media == x[2], x[3]) end
    V.marque = 2; sub(40); V.marque = 1; V.modele = "0xDA58F0E6EFC40711"; sub(70); if E().ouvert == 0 then r3(); sub(70) end; voir(string.find(E().media, "caisson") ~= nil and recu["cockpit.liste"].rangs == "", "pas de caisson dans cette voiture : il le dit"); rep.la = 1; sub(70); local l = string.split(recu["cockpit.liste"].rangs, "\n"); voir(#l == 5 and l[1] == "Volume général\t\t‹  80 %  ›" and string.find(l[4], "6 dB", 1, true) ~= nil, "les 5 lignes")
    bas.pDPAD_DOWN = true; sub(2); bas.pDPAD_DOWN = nil; sub(2); recu["cockpit.audio"] = nil; bas.pDPAD_LEFT = true; oreilles["mtx.audio"](rep); local dem; local e0 = vise.events.emit; vise.events.emit = function(k, v) if k == "cockpit.audio" and v.sens then dem = v end; e0(k, v) end; sub(2); bas.pDPAD_LEFT = nil; sub(2); voir(dem ~= nil and dem.cle == "booster" and dem.sens == -1, "flèche gauche : le réglage part à Subwoofer++")
    for _ = 1, 3 do bas.pDPAD_DOWN = true; sub(2); bas.pDPAD_DOWN = nil; sub(2) end; voir(E().sel == 4, "sur Égaliseur"); bas.pA = true; sub(3); bas.pA = nil; sub(3); voir(E().egal == 1 and E().sel == 0 and recu["cockpit.audio"].spectre == 1, "A : l'égaliseur s'ouvre, avec le spectre")
    bas.pDPAD_RIGHT = true; sub(2); bas.pDPAD_RIGHT = nil; sub(2); dem = nil; bas.pDPAD_UP = true; sub(2); bas.pDPAD_UP = nil; sub(2); voir(E().sel == 1 and dem ~= nil and dem.bande == 2 and dem.sens == 1, "bande suivante, un dB de plus"); bas.pB = true; sub(2); bas.pB = nil; sub(2); voir(E().egal == 0 and E().sel == 4 and E().ouvert == 1, "ROND : retour à la liste"); vise.events.emit = e0; V.modele = avant2; V.annee = an2; sub(5)
    if E().ouvert == 1 then r3() end; image(60)
end

print("SCRIPT BON")
