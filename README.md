# OBS Utils

OBS Utils est un plugin pour OBS Studio 33 qui facilite l’organisation du dock
**Sources**. Il permet de grouper et dissocier les éléments à la racine d’une
scène, et d’afficher des séparateurs visuels dans la liste.

## Télécharger et installer

Téléchargez le ZIP de votre plateforme dans la
[dernière release GitHub](https://github.com/SilvusTV/obs-plugin-utils/releases/latest).
Fermez OBS, ouvrez le ZIP et copiez le dossier ou bundle du plugin selon le
[guide d’installation](docs/utilisation.md#installer-mettre-à-jour-ou-retirer).
Au redémarrage, vérifiez qu’OBS Utils apparaît dans le gestionnaire de plugins.

| Plateforme | Contenu à copier |
| --- | --- |
| Windows x64, y compris OBS portable | Dossier `obs-plugin-utils` |
| macOS Apple Silicon | Bundle `obs-plugin-utils.plugin` |
| Linux x86_64, installation native | Dossier `obs-plugin-utils` |

Le chargement a été vérifié avec OBS 33.0.3 portable sous Windows.
Les paquets Linux et macOS ont passé la compilation et les CTest. Leur
chargement dans OBS reste à vérifier. Le paquet macOS est non notarisé.

## Utiliser le plugin

- **Ctrl+G** groupe les sources sélectionnées à la racine.
- **Ctrl+Maj+G** dissocie les groupes sélectionnés à la racine.
- Renommez un élément en `----` pour afficher une ligne ou en
  `-- Caméras --` pour afficher un séparateur titré. Le rendu vidéo est conservé.

Les opérations de groupe utilisent les commandes **Annuler** et **Rétablir**
d’OBS. En mode Studio, elles visent la scène de prévisualisation. Les touches
sont modifiables dans **Paramètres → Raccourcis**. Sur macOS, les raccourcis
par défaut utilisent la touche Contrôle physique.

[Guide utilisateur](docs/utilisation.md) ·
[Compilation et diffusion](docs/developpement.md) ·
[Validation dans OBS](docs/validation.md) ·
[Journal des versions](CHANGELOG.md)

Licence [GNU GPL version 2 ou ultérieure](LICENSE).
