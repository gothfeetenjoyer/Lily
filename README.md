# Lily

Une flûte lente qui se joue toute seule sur la **M-VAVE FM-1**, et un paysage en pixel art qui bouge avec chaque note.
Un firmware ambiant et génératif : une graine tirée au hasard à chaque allumage, d'où sortent basse, motif, mélodie et
drone ; une batterie qu'on peut enlever, un écho, une longue réverbe et l'éther.

![La rizière](docs/img/riziere.png) ![Le pylône](docs/img/pylone.png)

- **L'écouter et l'installer** : [gothfeetenjoyer.github.io/Lily](https://gothfeetenjoyer.github.io/Lily/) (Chrome ou Edge, FM-1 en USB)
- **Le manuel** : [MANUEL.md](MANUEL.md)

## Le construire

```
git clone --recurse-submodules https://github.com/gothfeetenjoyer/Lily && cd Lily
scripts/bootstrap.sh      # une fois : fm1-base, les outils JieLi, Python
./build.sh                # le firmware : app/build/lily.fwsc
./build.sh flash          # l'installer par USB
./build.sh --host         # le simulateur
./build.sh test           # les tests du moteur sonore
sh tests/scenarios.sh     # les écrans et les boutons, dans le simulateur
```

GitHub Actions fait tout cela à chaque envoi et met la page d'installation à jour depuis `main`.

## Licence et crédits

[MPL-2.0](LICENSE). Construit sur [fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal) et felucca-bsp,
de Felucca (Leo Kuroshita, Hügelton Instruments). Lettres : DotGothic16 et Zen Kaku Gothic New (SIL OFL 1.1,
`tools/fonts/`). Firmware indépendant, inspiré par Lily Chou-Chou, sans lien avec les auteurs du film et de la musique,
ni avec M-VAVE.
