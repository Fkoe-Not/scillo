# Format des fichiers de données bibliques

Chaque version de la Bible est un fichier JSON avec cette structure :

```json
{
  "version": "LSG",
  "name": "Louis Segond 1910",
  "language": "fr",
  "books": {
    "Genèse": {
      "1": {
        "1": "Au commencement, Dieu créa les cieux et la terre.",
        "2": "La terre était informe et vide...",
        "3": "Dieu dit: Que la lumière soit! Et la lumière fut."
      },
      "2": {
        "1": "Ainsi furent achevés les cieux et la terre..."
      }
    },
    "Jean": {
      "3": {
        "16": "Car Dieu a tant aimé le monde, qu'il a donné son Fils unique..."
      }
    }
  }
}
```

## Sources de données bibliques gratuites

- **OpenBible.info** : https://openBible.info/bible/
- **API.Bible** : https://scripture.api.bible/ (gratuit, 5000+ versions)
- **Getbible.net** : https://getbible.net/api (LSG, KJV, etc.)

## Script de téléchargement (Python)

```python
import requests, json

def download_bible(version_id, lang):
    """Télécharge une Bible depuis getbible.net"""
    url = f"https://getbible.net/v2/{version_id}.json"
    r = requests.get(url)
    raw = r.json()

    output = {"version": version_id, "language": lang, "books": {}}
    for book_data in raw.values():
        book_name = book_data["name"]
        output["books"][book_name] = {}
        for ch_num, ch_data in book_data["chapters"].items():
            output["books"][book_name][ch_num] = {}
            for v_num, v_data in ch_data["verses"].items():
                output["books"][book_name][ch_num][v_num] = v_data["verse"]

    with open(f"{version_id.lower()}.json", "w", encoding="utf-8") as f:
        json.dump(output, f, ensure_ascii=False, indent=2)
    print(f"✓ {version_id} sauvegardé")

download_bible("lsg", "fr")   # Louis Segond
download_bible("kjv", "en")   # King James
download_bible("neg", "fr")   # Nouvelle Édition Genève
```
