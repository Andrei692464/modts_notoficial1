# ModTS Runtime - cum il compilezi

1. Instaleaza Geode CLI si SDK (https://docs.geode-sdk.org/getting-started/geode-cli).
   Ai nevoie de SDK 6.0.0 (pentru GD 2.2091): `geode sdk update`.
2. In acest folder ruleaza: `geode build`
3. Rezultatul: `modts.runtime.geode` in folderul `build`.
4. Pune `modts.runtime.geode` langa ModTS-Installer.exe (impreuna cu fisierele .modts) si ruleaza installerul,
   sau copiaza-l direct in `geode\mods`.
5. Fisierele .modts se citesc din `<Geometry Dash>\modts` cand porneste jocul. Dupa ce adaugi unul nou, reporneste jocul.

Limite v0.1: setarile (ex. user-id) folosesc doar valoarea implicita din .modts; nu exista inca ecran de setari in joc.
"openProfile" foloseste ID-ul de CONT (account ID), nu user ID.
Codul nu a fost compilat de autor; daca primesti erori de compilare, trimite-le mai departe.

## Varianta fara instalare: compilare pe GitHub
1. Creeaza un repository nou pe github.com si incarca tot continutul acestui folder (inclusiv .github/workflows/build.yml).
2. Mergi la tab-ul Actions; workflow-ul "Build Binaries" porneste singur la fiecare incarcare (sau apesi Run workflow).
3. Cand termina (bifa verde), deschide rularea si descarca "Build Output" de la Artifacts. Contine modts.runtime.geode.
