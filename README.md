# Veka Background Creator

**Abysses** est un éditeur de fonds d’écran procéduraux au format 16:9. Garde [abysses.vk](abysses.vk) et [video.html](video.html) dans le même dossier. Elle calcule les courbes et leurs halos sans charger d’image.

![Quatre compositions dans les palettes Abysses, Orchidée, Lagon et Braise](variations.jpg)

## Windows x64

**[Télécharger Abysses.exe (49 Mo)](https://github.com/TheMiniBoss/Veka-Background-Creator/raw/refs/heads/windows/Abysses.exe)** · [Empreinte SHA-256](https://github.com/TheMiniBoss/Veka-Background-Creator/blob/windows/SHA256SUMS)

Le fichier contient le moteur Veka, l’éditeur et le module vidéo. Ouvre-le directement sous Windows 64 bits. Il n’est pas signé et son lancement sous Windows reste à tester. Si une bibliothèque Visual C++ manque, installe le [redistribuable Microsoft Visual C++ x64](https://aka.ms/vs/17/release/vc_redist.x64.exe).

## Lancement depuis les sources

Installe la commande `veka` depuis [Veka](https://github.com/TheMiniBoss/Veka/releases) sur Windows ou macOS. Ouvre un terminal dans le dossier contenant le fichier et lance l’éditeur.

```sh
veka run abysses.vk --size 1280x800
```

## Créer un fond d’écran

1. Clique sur **Nouvelle variation** ou règle la graine entre 0 et 9999. Chaque graine déplace les vagues de façon reproductible.
2. Augmente **Amplitude** pour accentuer les ondulations. **Fréquence** resserre les ondulations quand l’amplitude est supérieure à zéro. **Inclinaison** fait basculer la composition.
3. Ajuste le nombre de **Filaments** entre 0 et 64, choisis une palette et règle la largeur des halos avec **Diffusion**. **Luminosité** agit sur l’intensité des tracés.
4. Clique sur **Agrandir** pour masquer le panneau, puis sur **Réglages** pour le retrouver. **Original** rétablit la composition bleue de départ.
5. Choisis la taille de sortie, de 1280 × 720 à 3840 × 2160, puis clique sur **SVG**. Le fichier vectoriel contient le fond seul. Pour les systèmes qui exigent un PNG, ouvre le SVG dans un éditeur d’images et exporte-le à la taille souhaitée.

## Exporter une boucle MP4

1. Dans le panneau de droite, choisis la résolution puis règle **Boucle vidéo**. Commence par 1280 × 720, 6 secondes, 30 i/s et un mouvement de 36. La durée va de 2 à 30 secondes et les cadences disponibles sont 24, 30 et 60 i/s.
2. Clique sur **Vidéo** et enregistre la page HTML proposée. Elle contient les courbes et tous les réglages. Le fichier `video.html` du dépôt sert de modèle, garde-le intact.
3. Ouvre la page enregistrée dans Chrome ou Edge récent. L’aperçu tourne en boucle. Clique sur **Générer le MP4** puis sur **Télécharger le MP4**. Le calcul se fait localement avec WebCodecs, sans serveur ni envoi de l’image.
4. Active la répétition dans ton lecteur ou ton application de fond d’écran. Le MP4 H.264 est silencieux. Le lecteur décide du redémarrage automatique.

Le dessin est recalculé pour chaque image. Les deux oscillations font respectivement un et deux tours pendant la durée choisie. Pour 180 images, le fichier contient les positions 0 à 179. La position 180 est identique à la position 0, donc la lecture reprend sans doubler une image. La vitesse d’encodage ne change pas la durée de la vidéo.

Le rendu du navigateur peut différer légèrement du Canvas de Veka, surtout sur les halos. Le 4K à 60 i/s demande beaucoup de mémoire et dépend du codec disponible. En cas d’erreur, réessaie en HD à 30 i/s.

## Reproduire les exemples

Les valeurs suivent l’ordre des images, de gauche à droite puis de haut en bas. Conserve la graine **et** les réglages pour retrouver une composition.

| Palette | Graine | Amplitude | Fréquence | Inclinaison | Filaments | Diffusion | Luminosité |
|---|---:|---:|---:|---:|---:|---:|---:|
| Abysses | 0 | 0 | 100 % | 0 | 28 | 100 % | 100 % |
| Orchidée | 4 | 72 | 155 % | -35 | 52 | 84 % | 120 % |
| Lagon | 9 | 52 | 115 % | 65 | 21 | 130 % | 125 % |
| Braise | 13 | 60 | 130 % | 80 | 40 | 130 % | 100 % |

Les aperçus proviennent d’un test séparé des calculs et du rendu SVG. L’interface et la boîte d’enregistrement restent à valider dans Veka.
