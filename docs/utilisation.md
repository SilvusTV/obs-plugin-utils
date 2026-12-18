# Utiliser OBS Utils

| Raccourci | Effet |
| --- | --- |
| Ctrl+G | Regroupe au moins deux sources sélectionnées à la racine. Le groupe reçoit un nom unique et devient sélectionné. |
| Ctrl+Maj+G | Dissocie les groupes sélectionnés à la racine, y compris les groupes vides. Les sources libérées deviennent sélectionnées. |

Pour réunir une caméra et son cadre, sélectionnez les deux dans Sources puis
pressez Ctrl+G. Leur ordre relatif est conservé. Pour une sélection discontinue,
le bloc prend la place de l'élément sélectionné le plus haut dans la liste.
La superposition avec les lignes intercalées peut donc changer. Une sélection
comprenant un groupe à la racine bloque Ctrl+G. Les sélections dans le contenu
des groupes sont ignorées pour déterminer les cibles des raccourcis.

Utilisez les commandes Annuler et Rétablir du menu Édition. En mode Studio les
opérations visent la scène de prévisualisation. Les touches se règlent dans
Paramètres → Raccourcis, sous « OBS Utils ». Elles sont enregistrées par collection
de scènes. Sur Mac, le raccourci par défaut utilise la touche Contrôle physique.
Si vous attribuez la même combinaison à deux actions dans OBS, changez l'une
de leurs affectations dans les paramètres.

Dans Sources, renommez une source ou un groupe en « ---- » pour tracer une
ligne ou en « -- Caméras -- » pour afficher un titre entre deux lignes. Ces
éléments restent des sources ou des groupes ordinaires. Leur contenu et leur
rendu continuent de suivre les réglages OBS. Les commandes de visibilité, de
verrouillage, de sélection et de renommage restent disponibles.

Dans le dock Scènes, donnez l'un de ces noms à une scène et placez-la entre
les scènes à séparer. En mode liste, le trait s'étend sur la ligne de la
scène. En mode grille, le séparateur prend toute la largeur du dock et les
scènes suivantes reprennent sur une nouvelle rangée. Dans les deux modes,
cliquer sur un séparateur ne change pas la scène active. Utilisez son menu
contextuel pour le renommer ou le déplacer vers le haut ou vers le bas.

Faites un clic droit sur une autre scène dans le dock Scènes pour la
dupliquer, la renommer, la supprimer, enregistrer une capture ou ouvrir
ses filtres. Vous pouvez aussi afficher son projecteur en fenêtre ou sur
un écran. Pour transférer des filtres, utilisez Copier les filtres puis
Coller les filtres dans ce même menu. La suppression demande confirmation
et reste indisponible pour la scène Programme en mode Studio. Utilisez
le menu natif de la scène sélectionnée pour disposer de l'historique OBS.
Le clic droit conserve les scènes Programme et Prévisualisation.
La case « Afficher dans le multiview » contrôle la présence de la scène
cliquée dans les multiviews ouverts et enregistre ce choix dans la collection.

## Installer, mettre à jour ou retirer

Fermez OBS avant de copier ou retirer des fichiers. Vérifiez le SHA-256 de
l'archive avec Get-FileHash sous Windows, shasum -a 256 sous macOS ou sha256sum
sous Linux et comparez-le au fichier SHA256SUMS.txt.

| Système | Fichier à copier | Destination |
| --- | --- | --- |
| Windows x64, installation standard | Le dossier obs-plugin-utils de l'archive | `%ProgramData%\obs-studio\plugins` |
| Windows x64, OBS en mode portable | Le dossier obs-plugin-utils de l'archive | Le dossier `plugins` à la racine d'OBS portable, à créer si nécessaire |
| macOS Apple Silicon | obs-plugin-utils.plugin | ~/Library/Application Support/obs-studio/plugins |
| Linux x86_64 natif | Le dossier obs-plugin-utils de l'archive | `$XDG_DATA_HOME/obs-studio/plugins` (par défaut `~/.local/share/obs-studio/plugins`) |

Ces chemins ciblent OBS Studio 33. Sous Windows et Linux, le module
`obs-plugin-utils.dll` ou `obs-plugin-utils.so` doit se trouver directement
dans `obs-plugin-utils`, à côté du dossier `data`.

Pour une mise à jour, fermez OBS et remplacez le dossier ou bundle du plugin.
Si vous aviez installé une version précédente, retirez uniquement les fichiers
d'OBS Utils présents dans les anciens emplacements. Sous Windows, vérifiez
`obs-plugin-utils/bin/64bit` dans le dossier du plugin et, dans l'installation
OBS, `obs-plugins/64bit/obs-plugin-utils.dll` et
`data/obs-plugins/obs-plugin-utils`. Sous Linux, vérifiez
`${XDG_CONFIG_HOME:-$HOME/.config}/obs-studio/plugins/obs-plugin-utils`.

Rouvrez OBS et vérifiez dans le gestionnaire de plugins qu'OBS Utils est
chargé sans indicateur « Legacy ». Pour désinstaller, retirez le dossier ou
bundle du plugin après avoir fermé OBS. Les groupes créés et les noms saisis
restent enregistrés dans la collection de scènes.

Les archives de CI portent le suffixe unsigned. Sous macOS, utilisez un
paquet signé et notarisé pour une diffusion publique. La distribution
Flatpak est hors du paquet Linux préparé.
[Emplacements des plugins à partir d'OBS 33](https://obsproject.com/kb/legacy-plugin-developer-info) ·
[Chargeur Linux d'OBS 33](https://github.com/obsproject/obs-studio/pull/13594)
