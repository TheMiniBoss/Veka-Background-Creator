# Veka Background Creator

**Abysses** est un éditeur de fonds d’écran procéduraux au format 16:9. Il calcule les courbes et leurs halos sans charger d’image.

![Quatre compositions dans les palettes Abysses, Orchidée, Lagon et Braise](variations.jpg)

## Windows x64

**[Télécharger Abysses.exe (49 Mo)](https://github.com/TheMiniBoss/Veka-Background-Creator/raw/refs/heads/windows/Abysses.exe)** · [Empreinte SHA-256](https://github.com/TheMiniBoss/Veka-Background-Creator/blob/windows/SHA256SUMS)

La version 1.2 intègre Veka et le rendu vidéo local. Elle utilise Windows Media Foundation pour produire le MP4, sans navigateur. Ouvre-le directement sous Windows 64 bits. Il n’est pas signé et son lancement sous Windows reste à tester. Si une bibliothèque Visual C++ manque, installe le [redistribuable Microsoft Visual C++ x64](https://aka.ms/vs/17/release/vc_redist.x64.exe).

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

## Couleurs et composition

Dans **Palette**, sélectionne **Personnalisée**. Clique sur la pastille **Fond**, **Vagues** ou **Reflets**, puis règle les composantes rouge, verte et bleue de 0 à 255. **Inverser** échange les deux teintes lumineuses. **Surprise** génère un trio de couleurs. Pour revoir les réglages de départ sans écraser ton trio, utilise **Original**.

**Miroir horizontal** retourne la composition. **Épaisseur** règle la largeur des crêtes et des filaments. Le curseur **Aperçu de la boucle** montre une position du mouvement. Le SVG capture cette position alors que le MP4 parcourt la boucle complète. **Sens inverse** change le sens du mouvement.

![Exemples du rendu vidéo avec différentes couleurs et amplitudes](variations-1.2.jpg)

Pour retrouver le rendu violet et doré en haut à droite, choisis les valeurs RVB suivantes.

| Fond | Vagues | Reflets |
|---|---|---|
| 19, 5, 37 | 123, 32, 237 | 255, 182, 89 |

Règle la graine sur 8, l’amplitude sur 40, la fréquence sur 120 %, l’inclinaison sur −10 et les filaments sur 36. Active le miroir, choisis une épaisseur de 130 %, une diffusion de 94 % et une luminosité de 117 %.

## Exporter une boucle MP4

1. Ouvre **Abysses.exe**. Dans **Boucle vidéo**, règle la durée (2 à 30 secondes), la cadence (24, 30 ou 60 i/s) et le mouvement. Pour commencer, essaie 1920 × 1080, 6 secondes, 30 i/s et un mouvement de 36.
2. Clique sur **MP4**, choisis le dossier et le nom du fichier puis confirme. L’éditeur transmet les courbes au moteur local qui calcule chaque image à la demande. Le rendu Windows répartit les colonnes sur plusieurs cœurs et réutilise les dégradés précalculés. La fenêtre indique le nombre d’images et le temps restant estimé. Une boucle de 30 secondes à 60 i/s contient 1 800 images.
3. Attends la confirmation ou ferme la fenêtre de progression pour annuler. L’application remplace le fichier de destination uniquement si la finalisation a réussi.
4. Active la répétition dans ton lecteur ou ton application de fond d’écran. Le MP4 H.264 est silencieux. Le lecteur décide du redémarrage automatique.

Le dessin est recalculé pour chaque image. Les deux oscillations font respectivement un et deux tours pendant la durée choisie. Pour 180 images, le fichier contient les positions 0 à 179. La position 180 est identique à la position 0, donc la lecture reprend sans doubler une image. La vitesse d’encodage ne change pas la durée de la vidéo.

Les halos du moteur vidéo peuvent légèrement différer du Canvas. La disponibilité du H.264 en 4K à 60 i/s dépend du système. En cas d’erreur, essaie 1280 × 720 à 30 i/s. Sur Windows N, le Media Feature Pack peut être nécessaire.

## Vidéo depuis les sources

Dans la version lancée avec `veka run`, **Projet vidéo** enregistre un fichier `.job`. Sous Linux ou macOS avec un compilateur C et FFmpeg, voici un exemple pour un projet en 1920 × 1080 à 30 i/s. Adapte la taille, la cadence et le nom du projet aux paramètres choisis.

```sh
cc -O3 windows/render.c -lm -o render
./render Abysses-0.job | ffmpeg -f rawvideo -pixel_format nv12 -video_size 1920x1080 -framerate 30 -i - -c:v libx264 -crf 15 -movflags +faststart Abysses.mp4
```

Pour reconstruire l’exécutable Windows avec Zig 0.13.0, lance `.\windows\build.ps1` dans PowerShell à la racine du dépôt. Le script télécharge la CLI Veka et vérifie son empreinte avant compilation. Le rendu C et le raccord ont été testés sous Linux. L’encodeur Media Foundation reste à valider sous Windows.

Le moteur accepte les projets `.job` des versions 1.1 et 1.2. Pour vérifier le raccord, le sens inverse et la concordance entre le rendu intégral et le rendu par bandes, exécute ces commandes dans le dossier du dépôt.

```sh
cc -O3 windows/test-render.c -lm -o check-render
./check-render < Abysses-0.job
```

## Reproduire les exemples de la première image

Les valeurs suivent l’ordre des images, de gauche à droite puis de haut en bas. Conserve la graine **et** les réglages pour retrouver une composition.

| Palette | Graine | Amplitude | Fréquence | Inclinaison | Filaments | Diffusion | Luminosité |
|---|---:|---:|---:|---:|---:|---:|---:|
| Abysses | 0 | 0 | 100 % | 0 | 28 | 100 % | 100 % |
| Orchidée | 4 | 72 | 155 % | -35 | 52 | 84 % | 120 % |
| Lagon | 9 | 52 | 115 % | 65 | 21 | 130 % | 125 % |
| Braise | 13 | 60 | 130 % | 80 | 40 | 130 % | 100 % |

Les aperçus proviennent d’un test séparé des calculs et du rendu SVG. L’interface et la boîte d’enregistrement restent à valider dans Veka.
