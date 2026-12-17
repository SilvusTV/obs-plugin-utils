# Développer et distribuer

## Build local

Installez PowerShell 7, CMake 3.28 ou supérieur et le compilateur de
la plateforme. Utilisez Visual Studio 2022 avec C++ et le SDK Windows,
Xcode 26.5 avec le SDK macOS 26.5 sur Apple Silicon, ou Ubuntu 24.04 x86_64 avec Ninja et les paquets
APT du workflow. Sur macOS, exportez OBS_UTILS_BUNDLE_ID avec l'identifiant
attribué par le propriétaire.

Depuis la racine, exécutez :

    pwsh -NoProfile -File ./scripts/build.ps1

Le script construit le SDK OBS 32.2.1, puis le plugin. Pour utiliser un SDK
déjà préparé, appelez le script depuis PowerShell avec -SdkPrefix et le
tableau de préfixes CMake du SDK, des bibliothèques et de Qt. Le script
accepte aussi -CMake avec le chemin absolu de cmake. Les paquets et SHA-256
sont écrits dans dist/<plateforme>/<version>.

Les paquets ciblent le format des plugins tiers d'OBS Studio 33.
Windows et Linux placent le module directement dans `obs-plugin-utils/`,
avec les traductions dans `obs-plugin-utils/data/locale/`. macOS distribue
le bundle `obs-plugin-utils.plugin`. Le script contrôle ces chemins avant
de créer l'archive.
[Documentation du chargeur OBS 33](https://obsproject.com/kb/legacy-plugin-developer-info) ·
[Implémentation du chargeur Linux](https://github.com/obsproject/obs-studio/pull/13594)

Le SDK OBS est construit en suivant la méthode du modèle officiel avec les
cibles libobs et obs-frontend-api, puis l'installation Development. Le choix
de la version de référence OBS ne détermine pas une version minimale
compatible. Le ZIP OBS a été comparé aux octets de l'archive de référence
disponible localement. Les archives obs-deps produites par OBS sont
épinglées par SHA-256. Les trois archives Windows disponibles localement
ont été hachées. Les empreintes obs-deps macOS proviennent de la liste des
actifs GitHub et seront contrôlées au téléchargement. Windows et macOS
utilisent Qt 6.11.1. Linux utilise Qt 6.4.2 fourni par Ubuntu 24.04. APT
vérifie ses dépôts signés. Les révisions système et compilateurs des runners
peuvent évoluer.
[Modèle officiel](https://github.com/obsproject/obs-plugintemplate) ·
[OBS 32.2.1](https://github.com/obsproject/obs-studio/releases/tag/32.2.1) ·
[Actifs obs-deps](https://github.com/obsproject/obs-deps/releases/expanded_assets/2026-07-15) ·
[Qt sous Ubuntu](https://packages.ubuntu.com/en/noble/qt6-base-dev)

## Build des trois systèmes

Le workflow doit être présent sur la branche par défaut du dépôt GitHub.
Installez GitHub CLI, authentifiez-vous avec gh auth login et assurez-vous
d'avoir le droit de déclencher les workflows. Configurez la variable Actions
OBS_UTILS_BUNDLE_ID. Depuis le dépôt local, pour une branche distante main :

    pwsh -NoProfile -File ./scripts/build-matrix.ps1 -Ref main

Ajoutez -Repository propriétaire/dépôt pour désigner explicitement le dépôt.
La commande lance une exécution identifiée, attend la fin de la matrice et
télécharge ses trois artefacts dans artifacts/<id>. Elle utilise la session
GitHub CLI existante. Chaque compilation s'exécute sur un runner natif.

## Architecture et limites

- module.cpp gère le chargement et le déchargement. hotkeys.cpp enregistre
  les raccourcis OBS et transmet l'action au thread Qt.
- groups.cpp applique les opérations natives sur la scène éditée. Pour la
  dissociation, OBS décompose les transformations dans les paramètres
  des sources individuelles. Les compositions produisant un cisaillement,
  ainsi que le rendu des filtres appliqués au groupe lui-même, peuvent
  changer à la dissociation.
- history.cpp sérialise la scène, les groupes et la sélection. La
  restauration utilise les UUID et garde les éléments existants en vie
  pendant le remplacement des références. Les groupes recréés reprennent
  leurs paramètres enregistrés. L'historique vit dans la session OBS.
- separators.cpp dessine les séparateurs dans Sources et dans les deux modes du dock Scènes.
  Les détails internes Qt utilisés sont le nom sources, le type
  OBSSourceLabel et le slot RefreshItems. Vérifier ces points à chaque mise
  à jour OBS. Le rafraîchissement suit les événements de peinture Qt.
- Le déchargement suit le cycle normal de fermeture OBS. La suppression à
  chaud d'une DLL dont l'historique contient encore ses callbacks n'est
  pas prise en charge par l'API employée.

## Versionner le plugin

La version suit [SemVer](https://semver.org/lang/fr/). Utilisez 1.0.1 pour
une correction compatible, 1.1.0 pour une fonctionnalité compatible et
2.0.0 pour une rupture de compatibilité. Modifiez la version dans
CMakeLists.txt et ajoutez une entrée dans CHANGELOG.md. CMake génère le
fichier VERSION inclus dans le paquet. Le script de build s'en sert pour
nommer les archives et les artefacts CI.

Après validation, créez un commit de version puis un tag Git annoté qui
correspond à la version CMake, par exemple :

    git tag -a v1.0.0 -m "obs-plugin-utils 1.0.0"

La création d'un tag local ne publie rien. Pour reconstruire un tag déjà
disponible sur le dépôt GitHub, passez -Ref v1.0.0 au script de matrice.

Pour préparer la diffusion, poussez le tag vers le dépôt GitHub configuré.

    git push origin v1.0.0

Le workflow vérifie que le tag correspond à la version CMake et attend les
trois compilations. Il crée ensuite une release GitHub en brouillon avec
les ZIP Windows x64, macOS Apple Silicon et Linux x86_64, et un fichier
`SHA256SUMS.txt` commun. Dans GitHub, ouvrez le brouillon pour vérifier les
fichiers et publier après validation. Si vous signez les modules, remplacez
les ZIP concernés et recalculez le fichier d'empreintes avant la publication.

## Préparer une diffusion

1. Préparer la version du plugin, identifier le mainteneur et le dépôt public,
   confirmer l'identifiant macOS, puis établir les versions OBS compatibles
   à partir de la validation manuelle.
2. Préparer les paquets et les références du code source correspondant, avec
   le texte GPL et la mention de copyright héritée. Vérifier les SHA-256 et
   les procédures d'installation et de retrait.
3. Pour Windows, signer la DLL extraite avec SignTool et un certificat
   Authenticode géré par le propriétaire. Utiliser un certificat accessible
   dans le magasin ou via le fournisseur matériel, son empreinte en entrée et
   une URL d'horodatage RFC 3161 choisie par le propriétaire. Utiliser SHA-256
   pour le fichier et l'horodatage, puis vérifier avec signtool verify /pa.
   Refaire l'archive sous un nom distinct portant le suffixe signed.
4. Pour macOS, signer le bundle avec codesign, une identité Developer ID
   Application, le hardened runtime et un horodatage sécurisé. Envoyer un ZIP
   de notarisation à xcrun notarytool submit --wait avec un profil du trousseau
   CI. Après acceptation, joindre le ticket avec xcrun stapler staple et le
   vérifier avec xcrun stapler validate. Vérifier aussi la signature du bundle
   avec codesign --verify --strict, puis créer l'archive finale signée.
   Conserver secrets et clés dans les services de signature ou le trousseau
   de la machine dédiée.
   [Documentation Apple](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution/)
5. Recalculer les SHA-256 après signature et tester les paquets de diffusion.
   Vérifier le chargement via le gestionnaire de plugins sur chaque version
   majeure annoncée, y compris les futures versions avant de les ajouter.
   Préparer la page de téléchargement, le changelog, les plateformes
   vérifiées et le lien vers les sources. Après accord du propriétaire,
   créer une ressource dans OBS Studio Plugins sur le forum OBS avec ces
   informations. Consulter les règles et conditions de la catégorie au
   moment de la soumission.
   [Distribution selon OBS](https://github.com/obsproject/obs-plugintemplate/wiki/Distribute-Your-Plugin) ·
   [Ressources OBS](https://obsproject.com/forum/resources/)

Restent à renseigner le dépôt, le contact de maintenance, l'identifiant de
bundle et, pour les paquets signés, les
identités de signature et le profil Apple.
