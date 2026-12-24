# Zeus + Poséidon : remaster HD

Même jeu, même esthétique, même son, quatre fois plus de pixels par sprite.

Ce dossier accompagne le moteur de la branche `hd-remaster` d'Olympus. **Il ne contient aucun fichier du jeu** :
il faut posséder Zeus + Poséidon et fabriquer soi-même les images HD à partir de sa copie.

## Installation attendue

Les commandes ci-dessous partent d'un dossier de travail organisé ainsi :

| Dossier | Contenu |
|---|---|
| `game/` | Votre copie de Zeus + Poséidon. `DATA_HD/` y reçoit les sprites HD générés |
| `hd/`, `tools/` | Les scripts de ce dossier (`remaster/hd`, `remaster/tools`) |
| `models/remacri.pth` | Le modèle d'agrandissement Remacri, à télécharger séparément (il a sa propre licence) |
| `vendor/Olympus/` | Ce dépôt, branche `hd-remaster` |
| `venv/` | Python avec `numpy`, `pillow`, `torch` et `spandrel` |

## Jouer

Lancer `game/Remaster/Bin/Olympus.exe`. Molette = zoom (le détail HD se voit surtout entre 150 et 200 %).
Sauvegardes : `game/Remaster/Save`. Réglages : `game/Remaster/settings.txt`.

## Compiler le moteur

    cmake --build vendor\Olympus\build-ninja -j 6

(`vendor\Olympus\build-deps\llvm-mingw\bin` doit être dans le PATH ; l'exe est copié dans `game/Remaster/Bin`.)

## Tester sans jouer

    Olympus.exe --dev-city-shot "bigcity.pak" 2 sortie.png [--dev-stamp modele.txt]

Ouvre une aventure hors écran, zoome, mesure la fluidité et enregistre une capture (`menu` = écran d'accueil).

`--dev-ui <nom>` ouvre un panneau avant la capture : `goals`, `options<n>`, `storage`, `stamps`, `trade`, `world`, `tab<n>`, `info<n>` en ville ;
`mainmenu`, `loading`, `chooser`, `options`, `bitmap<n>` avec `menu`.

    Olympus.exe --dev-soak "bigcity.pak" 10 --dev-stamp modele.txt

Joue tous les épisodes en accéléré avec invasions, monstres et dieux provoqués, et compare la
partie avant et après rechargement. Finit par `SOAK OK`. Les parties sont écrites dans
`game/Remaster/Save/soak-*` : à supprimer ensuite.

    Olympus.exe --dev-city "titanesque/titanesque.pak" 5 12 --dev-stamp modele.txt --dev-shots prefixe

Construit une grande ville (palais, 12 domaines, 12 quartiers), la laisse grandir 5 ans, puis enchaîne
invasion de 20, invasion de 70 et conquête d'une cité, avec sauvegardes et rechargements en pleine bataille.
Finit par `CITY OK`. `OLYMPUS_DEV_COMPANIES=n` n'engage que n compagnies.

`--dev-army amazon|ares|navy` ajoute un sanctuaire d'Artémis ou d'Arès terminé et n'envoie que ses
guerriers au combat, ou construit six chantiers de trirèmes et fait arriver les invasions par la mer
(chantiers accélérés). `OLYMPUS_DEV_WARSHIPS=n` et `OLYMPUS_DEV_NATION=0..9` règlent l'escorte. Avec `--dev-soak`,
`OLYMPUS_DEV_AUTHORED=1` déclenche dès le début les invasions navales écrites par l'auteur. `OLYMPUS_DEV_WIPEOUT=1` anéantit l'armée partie en conquête.

## Aventures de fans

Testé avec 15 aventures françaises de https://masterofolympus.com, non fournies ici.
Pour en ajouter, télécharger le `.zip` puis :

    venv\Scripts\python.exe -I hd\install_adventures.py game\Adventures fichier.zip

## Interface

Barre latérale, boutons, icônes, portraits et illustrations sont en HD. Les tuiles de 16 px qui
forment le fond des fenêtres restent d'origine : affichées 1:1, la HD n'y ajoutait qu'un quadrillage.

## Reconstruire les sprites HD

    venv\Scripts\python.exe hd\build.py --game game
    venv\Scripts\python.exe hd\build_images.py --game game   (menus, chargements, cartes)

Les packs déjà faits sont ignorés ; `--only Zeus_Terrain` en refait un seul.

## Modifications du moteur

- `textures/hd-pack.*` lit `DATA_HD/*.hdp`. Sans pack, le sprite d'origine est utilisé.
- `Texture` a une densité (`hdScale`) ; les coordonnées et la logique du jeu ne changent pas.
- La ville est dessinée en 2x : le détail apparaît en zoomant.
- `text/game-text.*` : les textes français (Windows-1252) sont convertis à l'affichage.
- Corrigés : armées ennemies qui restaient sur la carte après leur repli, plantage d'un événement
  monstre sans emplacement valide, plantage du menu avec des dossiers accentués (l'exe est en UTF-8).
- Combat (`engine/vanilla-stats.cpp`) : les ennemis non grecs, les Amazones et les guerriers d'Arès lisent
  enfin leurs valeurs dans `Model/Figure_model_*.txt`. Avant, leurs coups ne faisaient aucun dégât.
- Les soldats envoyés à l'étranger ou renvoyés chez eux ne restent plus plantés sur la carte.
- Les recherches de chemin (chariots, artisans, loups) ne lisent plus la partie depuis un autre fil
  d'exécution : cela pouvait planter en quittant ou en perdant un épisode.
- Trirèmes : celles parties en conquête reviennent (elles étaient oubliées par la sauvegarde), un navire
  perdu à l'étranger est à reconstruire, et la coque reste visible pendant le combat.
- Les compagnies d'Artémis et d'Arès anéanties à l'étranger reviennent et sont complétées par le temple.
- Mêlée (`combat-timing.cpp`) : la cadence suit l'animation. La colonne « Frequency » du modèle, prise pour
  une vitesse d'attaque, est la composition des armées en %.
- Débarquements : troupes atlantes correctes, alliés conservés au rechargement ; des envahisseurs qui n'ont
  rien pu frapper pendant 180 jours (échoués sur un îlot) se retirent.
- Plantage en quittant le jeu corrigé (d3d11.dll déchargée trop tôt).
- Navires de guerre ennemis (`eenemywarshipaction.*`) : le nombre d'escorteurs écrit dans les aventures
  (points d'invasion par la mer, 9 à 16) était ignoré. Ils chassent la trirème la plus proche, sinon gardent
  le point de débarquement, tirent sur navires et soldats à portée (pas sur les bâtiments), puis repartent.
  24 au plus à la fois par attaquant, les suivants attendent. Réglable dans l'éditeur.
- Vitesse : « 1x » suit désormais le réglage d'usine (90 %) de `Zeus.exe`, soit 18 s par mois ; le moteur allait
  deux fois plus vite. Paliers de 0,3x à 8x, puis TURBO. `OLYMPUS_DEV_PACE=20` avec `--dev-load-recent` la mesure.
- Marche : 15 images par case comme dans `Zeus.exe` (10 auparavant) ; les pieds ne glissent plus.
- Chasse : comme dans `Zeus.exe`, le gibier se cherche sur toute la carte (60 cases auparavant), jusqu'à trois
  chasseurs par pavillon selon le personnel (un seul auparavant), chacun sa proie. Troupeaux de 7 bêtes, repousse
  plus lente. Une carte sans point de sanglier ni de cerf n'a pas de gibier, dans l'original non plus.
- Règles recalées sur l'original : coûts, risques d'incendie et d'effondrement par difficulté lus dans
  `Model/Zeus_Model_*.txt` ; employés des sanctuaires et de l'atelier de sculpture ; longueur des patrouilles par
  métier (`ePatrolBuildingBase::sMaxDistance`) ; attrait de l'abattoir et des arbres fruitiers ; durée de
  fabrication de l'huile et du vin.
- Maisons : l'eau s'épuise quand la fontaine ne passe plus ; la culture s'épuise en six mois environ sans visite.
- Impôts et travail : une maison vue par un percepteur paie chaque mois pendant 50 jours ; la part de travailleurs
  dépend de la difficulté, du salaire et de la santé, et les villas n'en fournissent pas.
- Commerce : une à trois caravanes ou navires à la fois selon les quotas, 8 chargements par sens et par caravane,
  12 par navire ; rien sans la moitié du personnel, plus d'importation à partir de 2000 drachmes de dette.
- Villas : elles embellissent leur quartier selon leur niveau (`Model/Zeus_Model_*.txt`) et déclinent si plus
  personne ne les dessert.
- Cueilleurs et bergers cherchent sur toute la carte ; stocks des ateliers, bergeries et laiteries, prix par
  défaut et rythme de retour des loups d'après `Zeus.exe`.
- Loups : comme dans `Zeus.exe`, ils voient le bétail à 7 cases (15 pas de marche auparavant), chassent plus souvent, et
  un berger, un chevrier ou un taureau aussi proche les fait renoncer. Un loup qui ne trouve plus le chemin de sa
  meute ne meurt plus sur place, et ne manque donc plus au rechargement.
- Scierie, fonderie, raffinerie d'orichalque, quai aux oursins et pavillon de chasse s'arrêtent à 5 chargements en
  stock (8 auparavant) ; marbre et marbre noir restent à 8.
- Mines et scieries (`eResourceCollectBuilding::setTeam`) : comme dans `Zeus.exe`, jusqu'à trois ouvriers selon le
  personnel, chacun rapportant un quart de chargement prêt aussitôt (un seul ouvrier et une transformation auparavant).
  Une fonderie à 4 cases du minerai passe de 8 à 12 chargements par an. L'hôtel des monnaies garde 3 chargements et
  frappe toutes les 17 journées. Un arbre abattu repousse en 57 jours (762 auparavant). Marbre : 9 chargements par an.
- Sauvegardes : les chemins encore cherchés en arrière-plan sont attendus avant d'écrire ; sinon un promeneur sur le
  point de partir était oublié.
- Vérification : `OLYMPUS_DEV_HUNT=n` avec `--dev-soak` (pavillon à n cases du gibier), `OLYMPUS_DEV_TRADE=1` (un an de commerce avec chaque
  partenaire) ou `=2` (sauvegarde avec des marchands en route), `OLYMPUS_DEV_VILLA=1` (attrait des villas),
  `OLYMPUS_DEV_WOLF=1` (mouton seul, gardé ou éloigné),
  `OLYMPUS_DEV_MINES=n` (production d'une mine de chaque sorte à n cases),
  `OLYMPUS_DEV_WATCH=années` avec
  `--dev-load-recent` (état d'une partie), `OLYMPUS_DEV_POINTS=1` (points de gibier d'une carte).
- Transports ennemis : leur propre image et leurs valeurs d'origine (100 points de vie en général, sans arme).
- Tracés de debug des invasions masqués, sauf avec `OLYMPUS_DEBUG_INVASIONS`.
- **Deux langues, français et anglais** : bouton « Langue » en haut à droite du menu principal, ou Options > Général > « Langue / Language », y compris en pleine partie. Le choix est gardé dans `settings.txt`.
  - Français : textes du jeu installé (`Zeus_Text.eng`, `Zeus_MM.eng`, `Model/Zeus eventmsg.txt`) et `Text/language.txt`.
  - Anglais : dossier `Text/English` (`dist-assets/Text/English` dans les sources). Les noms de cités et de dirigeants des anciennes sauvegardes suivent aussi.
  - Récits des épisodes et didacticiels : lus dans `Text/English/Zeus_MM.eng` (facultatif : celui d'un jeu anglais, ou une traduction). Aventures de fans : lues dans `Text/English/Adventures/<nom du .txt de l'aventure>` (facultatif). Ces textes appartiennent à leurs auteurs et ne sont donc pas publiés ici ; sans eux, seuls les titres et les descriptions des 16 aventures d'origine sont en anglais.
  - Noms de villes et de chefs écrits dans les aventures : table `Text/English/names.txt` (`français=anglais`, cp1252).
  - Restent en français : les voix.
  - Dans le code, un texte du moteur s'écrit `uiText("français", "English")`.
  - `--dev-lang en|fr` force la langue d'un test sans toucher aux réglages.

## À savoir

Les fichiers du jeu et les sprites HD qui en dérivent sont sous droits d'auteur : usage personnel.
Seuls le code du moteur et le pipeline peuvent être partagés.
