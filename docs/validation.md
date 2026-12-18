# Validation dans OBS

Utiliser une collection de test et noter la version OBS, son architecture,
le système, le thème et le paquet testé. Vérifier que le journal mentionne
le chargement du module. À partir d'une installation sans copie d'OBS Utils,
extraire le paquet dans l'emplacement indiqué par le
[guide d'installation](utilisation.md). Dans le gestionnaire de plugins,
vérifier qu'OBS Utils est chargé sans indicateur « Legacy » et sans erreur.
Sous Windows, répéter avec une installation portable et son dossier
`plugins`. Vérifier les libellés des raccourcis en français et en anglais
pour confirmer le chargement des traductions. Vérifier également qu'OBS
Utils disparaît du gestionnaire après retrait du paquet et redémarrage.

1. Créer trois sources A, B et C avec des couleurs, positions et tailles
   différentes. Grouper deux sources adjacentes, puis recommencer avec deux
   sources séparées par B. Contrôler l'ordre et les positions dans le
   rendu, ainsi que la sélection et le nom du nouveau groupe.
2. Sélectionner une source, puis un groupe avec une autre source.
   Ctrl+G doit laisser la scène et l'historique tels quels. Tester une
   sélection de sources à la racine et d'un enfant d'un autre groupe.
   Seules les sources à la racine entrent dans le groupe.
3. Dissocier simultanément deux groupes, dont un vide. Inspecter
   l'ordre des sources libérées, leur sélection et les transformations.
   Refaire l'essai avec rotation, échelle, recadrage et visibilité.
4. Annuler puis rétablir les deux opérations plusieurs fois. Vérifier les
   identifiants de sources par leur réutilisation, les propriétés des
   éléments, la sélection et l'absence de doublons. Modifier une autre scène
   entre deux essais et vérifier que l'action vise sa scène d'origine.
5. En mode Studio, utiliser deux scènes différentes pour Programme et
   Prévisualisation. Lancer chaque raccourci et vérifier la scène modifiée.
6. Modifier, effacer puis réattribuer les raccourcis dans les réglages.
   Changer de collection, redémarrer OBS et vérifier la persistance.
   Tester un appui long et Ctrl+Maj+G en vérifiant le nombre d'entrées
   d'historique produites.
7. Renommer des éléments en « ---- » et « -- Caméras -- ». Sélectionner,
   verrouiller, renommer puis faire défiler la liste. Changer de thème.
   Vérifier le rendu vidéo des sources. Dans Scènes, placer une scène
   « ---- » et une scène « -- Caméras -- » entre des scènes ordinaires.
   Passer en mode grille et vérifier que chaque séparateur occupe toute la
   largeur, même après une rangée incomplète. Vérifier que les scènes qui
   suivent reprennent à la première colonne. Redimensionner le dock, faire
   défiler la grille et déplacer des scènes de part et d'autre d'un séparateur.
   Vérifier qu'un clic sur un séparateur ne change pas la scène active et que
   les flèches du clavier le sautent. Déplacer et renommer le séparateur via
   son menu contextuel.
   Repasser en mode liste et vérifier que les deux séparateurs s'étendent
   sur leur ligne. Renommer une scène ordinaire en séparateur, puis lui
   rendre son nom initial, et vérifier que l'affichage suit chaque changement.
8. Enregistrer et recharger la collection, vérifier la structure, les
   séparateurs et le chargement du module. Fermer OBS et vérifier le journal
   de fermeture. Répéter avec le paquet de chaque plateforme candidate.
9. Activer A, puis faire un clic droit sur B. Fermer le menu avec Échap et
   vérifier que A reste sélectionnée et affichée. Rouvrir le menu de B,
   vérifier que les filtres visent B, puis ouvrir son projecteur en fenêtre
   et en plein écran. Vérifier que le projecteur montre B et que la sortie
   reste sur A. Répéter en liste, en grille et en mode Studio avec des scènes
   distinctes en Programme et en Prévisualisation. Vérifier le menu natif
   de la scène sélectionnée, le menu d'un séparateur et le changement de
   scène par clic gauche.
10. Dans le menu de B, dupliquer la scène, renommer la copie et enregistrer
    une capture de B. Copier les filtres de B, les coller sur sa copie et
    vérifier les réglages sur la copie. Annuler la demande de suppression,
    puis confirmer la suppression de la copie. Vérifier que ces commandes
    ciblent la scène cliquée et que A reste sélectionnée. En mode Studio,
    vérifier que le menu de la scène Programme désactive sa suppression
    quand une autre scène est sélectionnée en Prévisualisation.
11. Ouvrir un multiview, puis décocher et recocher « Afficher dans le
    multiview » pour une scène non sélectionnée. Vérifier la mise à jour
    immédiate du multiview, la persistance du réglage après rechargement
    de la collection et l'absence de transition.

Ces essais sont une procédure manuelle. CTest vérifie les noms de séparateurs, les règles de sélection et l'ordre des cibles indépendamment de l'interface OBS.
