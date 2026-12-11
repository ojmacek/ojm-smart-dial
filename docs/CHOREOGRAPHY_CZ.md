# V6.0.8 — Lines (schválený startup, nahrazuje „Nekonečno → laser“)

Návrh: design/startup-ignition-2026-12-03 (lines_middle_1to1.webp, náhled scratch lines.py). Časová osa náhledu
(animační ms) se přehrává 1,25× rychleji, hold loga s nápisem je natažený na 1,3 s. Firmware zatím hraje pohled
prostředního displeje krabičky (Drive, master; logo je jen tam) — deska je zatím jedna a role nejsou. Kuličky
startují 40 px za vnějšími displeji, proto první ~0,75 s je na samotném Torusu tma (čáry jedou přes boční displeje).
S rolemi ukáže Energy/Performance jen svůj úsek čar a pak své UI.

| Čas od startu | Děj |
|---|---|
| 0–1000 ms | Dvě kuličky se stuhou a čarou jedou zleva a zprava konstantní rychlostí (na tomto displeji od ~750 ms). |
| 1000 ms | Srážka uprostřed: bílá hvězda (paprsky 80/30/10 px), jádro, 10 jisker; čáry se do 1,44 s vytratí. |
| 1000–1080 ms | Z hvězdy vyletí dvě kuličky na začátky obrysů. |
| 1080–2320 ms | Dva lasery: A obkreslí OJM, B SYSTEMS (s jiskrami, jemný dojezd; mezi písmeny laser překlouzne). |
| 2240–2880 ms | Logo se naplní bílou, obrysy se rozplynou. |
| 2960–3440 ms | Pod logem najede malé „powered by CANertia“ (grafika uživatele). |
| 3440–4740 ms | Hold loga s nápisem (nic se neposílá). |
| 4740–5100 ms | Logo se vrátí do obrysu, nápis zmizí. |
| 5020–5780 ms | Tytéž lasery obrysy znovu objedou a odeberou. |
| 5780–6060 ms | Lasery jako kuličky přeletí na vrchol střechy (233,199), tam se potkají: malá hvězda. |
| 6060–6700 ms | Rozdělí se na dvě kuličky: přední kreslí kapotu k nosu, zadní střechu, záď, spoiler a zadní hranu. |
| 6500–6980 ms | Laser dokreslí okno a boční linku; křídlo vyjede na úhel zvoleného Aero režimu (od 6610 ms). |
| od 6980 ms | UI Halo 2: prstenec od horní značky (520 ms), texty (320 ms). |

Auto se kreslí tahem UI (6 cest ART_PATHS, šířka 1,7 px, alfa 230), takže poslední snímek startupu je pixelově shodný
s prvním snímkem UI (render_test). Kuličky, hvězdy a jiskry jsou bílé, laserová linka #DCE5FF, logo čistě bílé.
Každá položka je čistá funkce času; rostoucí/mizející obrysy a cesty auta se poškozují jen v úseku mezi minulým a
nynějším snímkem, pohyblivé prvky svými sloty, změna plnění/průhlednosti obrysu celým logem (max ~38 k px/snímek).
Vstup startup přeskočí; CAN běží celou dobu. Ve Studiu (startup.py) tytéž vzorce.

# V6.0.6 — Nekonečno → laser

| Čas od startu | Děj |
|---|---|
| 0–1034 ms | Dvě kuličky se stuhou vjedou z levého a pravého okraje a každá nakreslí jednu půlku ∞ stejnou konstantní rychlostí 0,5 px/ms; uprostřed se míjí v 0,65 s. |
| 1034–1254 ms | Kulička A odjede pravým koncem s malým zábleskem; čára ∞ se do 1,41 s vytratí. |
| 1034–2750 ms | Kulička B zrychlí přes spojku do O na rychlost laseru 1,72 px/ms a obkreslí všech 11 obrysů loga s jiskrami (na konci jemný dojezd). |
| 2690–3540 ms | Celé logo se najednou rozsvítí do bílé; obrysy laseru se rozplynou. |
| 3690–4590 ms | Hold celého loga (jeden přenos, pak nic). |
| 4590–5390 ms | Logo se zavře do bílé tečky, ta vystoupá a zmizí. |
| 5390–6490 ms | Titan: střecha, zbytek obrysu s tečkami, křídlo vyjede na úhel zvoleného Aero režimu. |
| od 6490 ms | UI Halo 2: prstenec se rozběhne od horní značky (520 ms), texty najedou (320 ms). |

Poslední snímek Titanu je pixelově shodný s prvním snímkem UI (render_test).
Stuha, hvězda a jiskry jsou bílé; laserová linka má jemný odstín #DCE5FF,
logo je čistě bílé. Vstup startup přeskočí a hned se zpracuje; CAN běží celou dobu.
Geometrie a časová tabulka (krok 0,25 ms) se spočítají jednou v setup(); každá fáze
je čistá funkce času, takže jde překreslit po libovolných obdélnících.
Rostoucí ∞ a laser poškozují jen nově nakreslený úsek; rozsvícení loga celé logo.
