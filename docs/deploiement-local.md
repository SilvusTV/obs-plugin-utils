# Déployer OBS Utils

Cette procédure sert à installer ou mettre à jour le plugin sur l’instance
OBS Studio 33 utilisée par le propriétaire et à préparer une release GitHub.
Utiliser le dépôt de travail `D:\Dev\OBS\obs-plugin-utils`. Le projet
historique `D:\AE\SALES\obs-plugin-utils` est en lecture seule.

## Préparer le paquet local

1. Identifier l’instance OBS cible, sa version, son architecture et son
   mode d’installation. Sous Windows, vérifier en particulier si l’instance
   est portable et relever sa racine. Si plusieurs instances correspondent
   à la demande, demander laquelle utiliser avant de modifier leurs fichiers.
2. Depuis la racine du dépôt, compiler la copie de travail avec la commande
   ci-dessous. Le script lance CTest avant de préparer le ZIP. Si la
   compilation ou les tests échouent, corriger la cause et relancer avant
   l’installation. Voir les [prérequis du build](developpement.md#build-local).

   ```powershell
   pwsh -NoProfile -File ./scripts/build.ps1
   ```

3. Prendre le ZIP produit par cette exécution dans
   `dist/<plateforme>/<version>/`. Comparer son empreinte avec l’entrée
   correspondante de `SHA256SUMS.txt`. Sous Windows, utiliser
   `Get-FileHash -Algorithm SHA256` sur le ZIP. En cas d’écart, arrêter
   l’installation et reconstruire le paquet.
4. Extraire le ZIP dans un dossier temporaire. Sous Windows et Linux,
   vérifier que le module `.dll` ou `.so` se trouve directement dans
   `obs-plugin-utils`, à côté de `data`.

## Installer ou mettre à jour

| Instance cible | Élément à copier | Dossier parent |
| --- | --- | --- |
| Windows x64, standard | `obs-plugin-utils` | `%ProgramData%\obs-studio\plugins` |
| Windows x64, portable | `obs-plugin-utils` | `plugins` à la racine de l’instance portable |
| macOS Apple Silicon | `obs-plugin-utils.plugin` | `~/Library/Application Support/obs-studio/plugins` |
| Linux x86_64, OBS natif | `obs-plugin-utils` | `$XDG_DATA_HOME/obs-studio/plugins` ou `~/.local/share/obs-studio/plugins` par défaut |

1. Fermer OBS normalement et vérifier que le processus de l’instance
   cible est arrêté avant de toucher à ses fichiers.
2. Si une version est installée, déplacer son dossier ou bundle vers une
   sauvegarde hors des chemins analysés par OBS. Vérifier aussi les anciens
   emplacements indiqués dans le [guide d’installation](utilisation.md#installer-mettre-à-jour-ou-retirer).
   Si une ancienne copie existe, sauvegarder uniquement ses fichiers OBS
   Utils hors de ces chemins et relever leur emplacement d’origine.
3. Créer le dossier parent si nécessaire et copier le dossier ou bundle
   complet du paquet. Vérifier le chemin final pour éviter un dossier
   `obs-plugin-utils` imbriqué dans un autre du même nom.

## Vérifier et revenir en arrière

1. Relancer l’instance cible et vérifier qu’OBS Utils apparaît dans le
   gestionnaire de plugins sans indicateur « Legacy ». Confirmer dans le
   journal OBS que le module s’est chargé sans erreur.
2. Dans une collection de test, vérifier le groupement et la dissociation
   à la racine, Annuler et Rétablir, puis un séparateur dans Sources.
   Suivre la [procédure de validation](validation.md) pour les essais détaillés.
3. En cas d’échec, fermer OBS, déplacer le nouveau paquet hors des chemins
   de chargement, remettre les éléments sauvegardés à leur emplacement
   d’origine et relancer OBS. Pour une première installation, le retrait du
   nouveau paquet suffit.
4. Indiquer au propriétaire la version déployée, l’instance OBS, le chemin
   d’installation, les vérifications effectuées et l’emplacement de la
   sauvegarde. Si OBS ne peut pas être lancé, signaler que le chargement
   reste à vérifier.

## Préparer une release GitHub

1. Vérifier le dépôt distant avec `git remote -v` et la session GitHub CLI
   avec `gh auth status`. Pour une diffusion personnelle, utiliser un dépôt
   **privé**. La visibilité des téléchargements suit celle du dépôt. Vérifier
   que GitHub Actions est activé, que `build.yml` est sur la branche par
   défaut et que la variable Actions `OBS_UTILS_BUNDLE_ID` contient
   l’identifiant macOS choisi par le propriétaire.
2. Mettre à jour la version dans `CMakeLists.txt` et documenter les
   changements dans `CHANGELOG.md`. Créer le commit de version et le
   pousser sur la branche distante prévue. La matrice compile le contenu de
   la référence distante.
3. Depuis la racine du dépôt, lancer la matrice sur cette branche. Ici,
   `main` est la branche de release. Le script attend les trois builds et
   télécharge leurs artefacts dans `artifacts/<id>/`. Pour cibler un autre
   dépôt configuré, ajouter `-Repository propriétaire/dépôt`.

   ```powershell
   pwsh -NoProfile -File ./scripts/build-matrix.ps1 -Ref main
   ```

4. Vérifier le résultat des trois builds et les SHA-256 des ZIP Windows
   x64, macOS Apple Silicon et Linux x86_64. Tester le chargement dans OBS
   pour chaque plateforme annoncée comme validée.
5. Vérifier que le tag est libre et le créer sur le commit validé. Pousser
   le tag vers le dépôt cible. Les commandes ci-dessous illustrent la
   version `1.2.3`. Remplacer cette version par celle de `CMakeLists.txt`
   et `origin` par le remote confirmé si nécessaire. Vérifier que `HEAD`
   désigne le commit validé avant de lancer ces commandes.

   ```powershell
   git tag -a v1.2.3 -m "obs-plugin-utils 1.2.3" HEAD
   git push origin v1.2.3
   ```

6. Suivre dans GitHub Actions l’exécution déclenchée par le tag.
   Le workflow vérifie la correspondance entre le tag et la version du
   paquet, reconstruit les trois ZIP et crée une release en brouillon avec
   un `SHA256SUMS.txt` commun. Si une étape échoue, consulter le journal
   du job avant de relancer.
7. Dans **Releases**, vérifier le tag, les notes, les trois ZIP non signés
   et leurs empreintes. Présenter le brouillon au propriétaire et publier
   la release GitHub après son accord. Indiquer son lien, les plateformes
   testées dans OBS et celles dont seul le build a été validé. La procédure
   s’arrête à GitHub.

Voir le [guide de développement](developpement.md#versionner-le-plugin)
pour le versionnage et la préparation des paquets signés.
