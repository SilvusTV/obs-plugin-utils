# Maintenance

- Le code du module est dans src/, la documentation dans docs/ et les
  tests CTest dans tests/.
- Compiler avec pwsh -NoProfile -File ./scripts/build.ps1. Les sorties
  locales se trouvent sous build/ et dist/.
- Lancer la matrice distante avec pwsh -NoProfile -File
  ./scripts/build-matrix.ps1 -Ref main depuis un dépôt configuré.
- Garder le périmètre aux groupes à la racine, à leur historique et aux
  séparateurs dans Sources. Suivre .clang-format et .editorconfig.
- Vérifier les versions et empreintes des dépendances sur les sources
  officielles. Tenir à jour les procédures de validation et d'installation.
- Le projet historique D:\AE\SALES\obs-plugin-utils est en lecture seule.
  Ne pas intégrer les caches, profils, binaires ou données de ce dossier.
