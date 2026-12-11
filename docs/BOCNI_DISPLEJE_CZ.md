# Boční displeje — instrukce (startup „Lines“ přes celou krabičku)

Stav 6.0.8: firmware hraje jen pohled **prostředního** displeje krabičky (srážka, logo, auto). Boční části
„Lines“ jsou navržené (design/startup-ignition-2026-12-03/lines_box_hq.webp), ale nejsou implementované.
Tento dokument je postup, až budou desky pro Energy (vlevo) a Drive (uprostřed) vedle Performance (vpravo).

## 0. Co se musí rozhodnout s uživatelem předem

1. **Skutečná rozteč displejů v px.** Náhled počítá s roztečí středů 560 px (mezera 94 px), to je odhad. Změřit
   v krabičce vzdálenost středů displejů v mm a přepočítat roztečí pixelů AMOLEDu:
   `ST_PITCH = vzdálenost_středů_mm / (průměr_aktivní_plochy_mm / 466)`. Bez toho čáry nenavazují.
2. **Rychlost čar při jiné rozteči:** buď stejný čas srážky (HIT 1250 animačních ms; kuličky pak jedou rychleji),
   nebo stejná rychlost 0,757 px/ms (animační) a dřívější start (startup se prodlouží). Ukázat oba náhledy.
3. **Co boční displeje dělají mezi 1,44 s a 6,98 s.** V náhledu jsou černé (logo je jen uprostřed) a jejich UI
   najede spolu s prostředním. Uživatel to schválil v náhledu; nic nového nevymýšlet, jen se zeptat, jestli to
   na skutečné krabičce nepůsobí prázdně.
4. **Nový CAN rámec SYNC** (bod 3) je změna protokolu → souhlas uživatele + CAN_PROTOCOL.md + Studio.
5. **Konec startupu na Drive:** auto na konci je teď auto UI Performance (boční pohled, křídlo). Prostřední displej
   bude Drive — jeho UI zatím neexistuje. Buď Drive UI začne stejným autem (náhled ukazoval Drive Mode s autem),
   nebo se konec startupu přizpůsobí Drive UI. Platí pravidlo: poslední snímek startupu == první snímek UI.

## 1. Role (volba při kompilaci)

Plánované „jádro + role“ (CONTINUE_HERE_CZ.md): `#define TORUS_ROLE` 0 = Energy (vlevo), 1 = Drive (uprostřed),
2 = Performance (vpravo); tři .bin z jednoho zdroje (`export_firmware.py` ×3, `package_release.py` všechny tři).
Pořadí v krabičce: Energy · Drive · Performance.

## 2. HaloStartup.h — co změnit

Vše je už napsané v souřadnicích prostředního displeje (střed 233). Pro displej `d` (0, 1, 2) se jen posune:
`lokální_x = x_prostředního + (1 - d) * ST_PITCH`.

- `st_ball_x()`: přičíst posun. Start kuliček zůstává 40 px za vnějšími displeji:
  `ST_BALL_FROM = ST_PITCH + 233 + 40` (teď 833 = 560 + 233 + 40).
- Kreslit **na všech rolích**: čáry a kuličky (mimo obrazovku se samy oříznou; `from` = −4 / 470 platí, protože
  start kuliček je vždy mimo displej).
- Kreslit **jen uprostřed** (`ST_MIDDLE`): hvězda srážky, lasery, logo, „powered by CANertia“, hvězda na střeše,
  auto, křídlo, a jejich poškozování v `startup_mark_damage` (stejná podmínka, jinak zbytečné obdélníky).
- `startup_total_ms` stejné na všech třech (UI najedou společně, jako v náhledu).
- Boční role: poslední snímek startupu je černý → vstup do UI nesmí „adoptovat“ (`damage_adopt`); použít cestu jako
  u přeskočeného startupu (celá obrazovka jednou) nebo vlastní najetí UI té role. Render_test kontrolu
  „poslední snímek == první snímek UI“ pro boční role nahradit kontrolou „čistý přechod“.
- **Samostatný Torus** (jediná deska, žádný master na CANu): přehraje celý prostřední pohled jako teď — dial musí
  fungovat sám. Viz bod 3 (timeout).

## 3. Synchronizace přes CAN (návrh, schválit)

Desky nabíhají různě rychle (PSRAM, kalibrace AA), proto start podle vlastního `millis()` nestačí.

- **Drive = master.** V `setup()` místo okamžitého startu pošle rámec SYNC hned po `can_begin()` a pak každých
  100 ms po celou dobu startupu: `[0xA5, id_startupu, elapsed_lo, elapsed_hi]` (elapsed = ms od jeho startu).
  ID navrhnout mimo rezervované 0x201–0x203/0x301–0x303/0x211–0x213/0x401 (např. 0x0F0), zapsat do
  CAN_PROTOCOL.md; Studio ho jen zobrazí v CAN logu.
- **Boční role** po `can_begin()` drží černou obrazovku (`e = 0`) až 600 ms a čekají na SYNC:
  - přijde → `startup_started = millis() - elapsed` (latence rámce < 1 ms, rozdíl TE fází max 16,6 ms — přijatelné);
  - nepřijde → samostatný režim: celý prostřední pohled lokálně (bod 2).
- Pozdní SYNC (Drive nabíhal déle) jen posune čas dopředu nebo dozadu: scéna je čistá funkce času, posun dozadu
  už teď vyvolá jedno překreslení celé obrazovky (`e < startup_previous`). Nic dalšího není potřeba.
- Přijímání: nový ID v CAN workeru jen přidat (audit hlídá, že žádný původní řádek CanTransport.h se nezmění), do
  hlavní smyčky předat přes stávající frontu jako ostatní rámce. Žádné čekání v `loop()` — jen stav „čekám na SYNC“.
- Vstup (otočení/klik) startup přeskočí jen na tom Torusu, kde se stal. Zvážit s uživatelem, jestli má přeskočit
  všechny tři (pak SYNC s příznakem „skip“).

## 4. Testy a ověření

- `render_test.cpp`, `compare_startup.py`, `test_startup_gaps.py` spouštět pro všechny tři role
  (`-DTORUS_ROLE=0/1/2`); každý snímek == čistý render, fast == reference AA.
- Nový nástroj (návrh `tools/compose_box.py`): poskládá snímky tří rolí do obrázku krabičky (rozteč ST_PITCH)
  a porovná s náhledem lines_box_hq.webp; kontrola, že čára na hraně displeje navazuje (stejné y = 233, stejná
  rychlost, posun přesně ST_PITCH).
- Test synchronizace na hostu: dvě instance času (master/slave), SYNC se zpožděním 0 / 300 / 900 ms a bez SYNC →
  slave se srovná, resp. přehraje samostatný pohled.
- Na desce: Serial `startup ...` na každé roli; vizuálně tři desky vedle sebe (natočit video pro uživatele).
- Studio: zobrazit SYNC v CAN logu; startup ve Studiu může ukázat všechny tři displeje (volitelné, zeptat se).

## 5. Dokumentace a revize

Nová revize (kopie poslední složky), verze dle CLAUDE.md. Aktualizovat CHOREOGRAPHY_CZ.md (tabulka pro boční
displeje), CAN_PROTOCOL.md (SYNC), AGENTS.md (role, SYNC, samostatný režim), VALIDATION.md, CHANGELOG.md,
CONTINUE_HERE_CZ.md; `audit_theme.py` povolit změny CanTransport.h jen přidáním řádků. Nic neflashovat ani
nepushovat bez pokynu uživatele.
