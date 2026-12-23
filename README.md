# Veka Background Creator

**Abysses** est un éditeur de fonds d’écran procéduraux au format 16:9. Toute l’application tient dans [abysses.vk](abysses.vk). Elle calcule les courbes et leurs halos sans charger d’image.

![Quatre compositions dans les palettes Abysses, Orchidée, Lagon et Braise](variations.jpg)

## Lancement

Installe la commande `veka` depuis [Veka](https://github.com/TheMiniBoss/Veka/releases) sur Windows ou macOS. Ouvre un terminal dans le dossier contenant le fichier et lance l’éditeur.

```sh
veka run abysses.vk --size 1280x800
```

## Créer un fond d’écran

1. Clique sur **Nouvelle variation** ou règle la graine entre 0 et 9999. Chaque graine déplace les vagues de façon reproductible.
2. Augmente **Amplitude** pour accentuer les ondulations. **Fréquence** resserre les ondulations quand l’amplitude est supérieure à zéro. **Inclinaison** fait basculer la composition.
3. Ajuste le nombre de **Filaments** entre 0 et 64, choisis une palette et règle la largeur des halos avec **Diffusion**. **Luminosité** agit sur l’intensité des tracés.
4. Clique sur **Agrandir** pour masquer le panneau, puis sur **Réglages** pour le retrouver. **Original** rétablit la composition bleue de départ.
5. Choisis la taille de sortie, de 1280 × 720 à 3840 × 2160, puis clique sur **Exporter en SVG**. Le fichier vectoriel contient le fond seul. Pour les systèmes qui exigent un PNG, ouvre le SVG dans un éditeur d’images et exporte-le à la taille souhaitée.

## Reproduire les exemples

Les valeurs suivent l’ordre des images, de gauche à droite puis de haut en bas. Conserve la graine **et** les réglages pour retrouver une composition.

| Palette | Graine | Amplitude | Fréquence | Inclinaison | Filaments | Diffusion | Luminosité |
|---|---:|---:|---:|---:|---:|---:|---:|
| Abysses | 0 | 0 | 100 % | 0 | 28 | 100 % | 100 % |
| Orchidée | 4 | 72 | 155 % | -35 | 52 | 84 % | 120 % |
| Lagon | 9 | 52 | 115 % | 65 | 21 | 130 % | 125 % |
| Braise | 13 | 60 | 130 % | 80 | 40 | 130 % | 100 % |

Les aperçus proviennent d’un test séparé des calculs et du rendu SVG. L’interface et la boîte d’enregistrement restent à valider dans Veka.
