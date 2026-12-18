# NeoST Megademo — bilan des demandes

## Version dix minutes

| Séquence | Réalisation |
| --- | --- |
| Cube à billes | Le cube reste intact. Le déplacement latéral produit une accélération relative. La rotation ralentie, la gravité, les collisions et les deux masses sont conservées. |
| Corniche | 60,48 secondes de route. Le relief de 336 pas revient neuf fois. La courbure varie indépendamment et change de signe. La projection des décors suit les mêmes virages. Une crête peut masquer les objets éloignés. |
| Animaux | Aigle, cheval et papillon en volumes pleins articulés, avec éclairage, faces cachées et ciel en dégradé. Les 320 lumières forment l’entrée et la sortie de chaque animal. Le morphing géométrique précède ce bestiaire. |
| Solides pleins | Cube, sphère, étoile, torsade puis moniteur, d’un seul maillage de 54 faces qui se déforme. Deux gemmes tournent autour. NeoST s’écrit dans la dalle. |
| Cube final | Chacune des six vues possède un effet animé. Les faces utilisent des miniatures et des effets locaux. Elles ne rejouent pas les six moteurs en parallèle. |
| Disquette | Le programme AUTO passe de 352 404 à 243 586 octets. Les neuf illustrations et les textures sont lues pendant les transitions. Conserver la disquette dans le lecteur A. |
| Durée | La partition occupe 31 008 trames PAL, soit 10 min 20 s à 50 Hz hors démarrage. Le générique commence à 10 min. |

## Limites

- Le moteur de la corniche est original. Je ne peux pas confirmer une analyse du code de la disquette originale de Vroom ni une équivalence avec ce jeu. Les panneaux et les palmes ont cinq tailles, ce qui peut encore rendre leur grossissement visible par paliers.
- Cadence mesurée sur ST dans NeoST, en images par seconde : 50 pour le titre, le portrait, la corniche, le vortex, les remerciements et le générique ; 45 à 50 pour le lac et le cube souvenir ; 25 à 29 pour le vol, Caldeira et le morphing ; 12 à 17 pour les volumes 3D. Ces derniers sont limités par le remplissage en quatre plans d’un 68000 à 8 MHz. Les faces sont triées par profondeur moyenne, sans découpe des intersections.
- Les cadences de calcul varient selon les effets. Les essais portent sur NeoST PAL 1 Mo, ST et STE. Un premier essai sur un 1040 STE réel de 1 Mo a été filmé (écran cathodique, 3 min 37 d’extraits montés, reçu le 2026-12-17, TOS non précisé ; version d’avant les corrections de sortie) [A] : les palettes par timer B, la bordure basse, quatre images Spectrum 512 et leurs lectures du disque y passent. La comparaison est visuelle ; la cadence et les délais du lecteur restent à mesurer sur le fer, et la démo reste à voir sur un ST sans E.
- Le fichier references.txt documente les choix d’hommages. La sélection est partielle. Les deux lignes centrales citent groupes et productions. Le ruban inverse cite les musiciens. VERHILLE Arnaud passe une seule fois par boucle.

## Choix conservés

- Le titre définitif est NeoST Megademo. VibeCoding apparaît uniquement dans les remerciements, parmi les démos qui ont donné des idées.
- Les billes dorées passent directement au corail. La ville et ses reflets remplacent le damier liquide. Le titre rejoint directement le portrait de la pilote.
- Les neuf images utilisent 48 couleurs par ligne (règle du format .SPU), converties par le convertisseur Spectrum 512 de NeoST ; seules les couleurs qui changent d'une ligne à la suivante sont stockées, ce qui garde huit pistes par image.
- La route conserve la ville au loin. Les immeubles de proximité et les portiques ont été retirés. Caldeira est une séquence automatique avec tirs et impacts chorégraphiés.
- Les fontes bitmap des remerciements utilisent des glyphes retravaillés avec des biseaux et des reflets. Les groupes sont réservés au grand défilement. Le petit bandeau change de dégradé toutes les deux trames.
