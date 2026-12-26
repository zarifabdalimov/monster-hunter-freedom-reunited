"""What the materials of Portable 3rd are in Freedom Unite. A material with the same name in both games is not listed. The others
are of monsters that only P3 has: they become the same part of a monster with a similar place in the game.

  Arzuros: Congalala     Qurupeco: Yian Kut-Ku   crimson Qurupeco: Khezu   Barroth: Daimyo Hermitaur   Volvidon: Gendrome
  Barioth: Blangonga     sand Barioth: Tigrex    Duramboros: Gravios and Monoblos                      Uragaan: Basarios
  Agnaktor: Rathalos     glacial Agnaktor: Plesioth    Zinogre: Kirin and Rajang      Jhen Mohran: Lao-Shan Lung
  Amatsu: Kushala Daora  Alatreon: Fatalis"""
SAME = {
    # wood, ore, bones and pelts
    "Yukumo Wood": "Ivy", "Yukumo Wood+": "Dragonmoss", "Yukumo Ticket": "Pokke Ticket", "Pirate J Ticket": "Pokke Ticket+", "Commendation+": "Commendation G",
    "Bealite Ore": "Disk Stone", "Pelagicite Ore": "Ice Crystal", "Isisium": "Ice Crystal", "Gracium": "Novacrystal", "Fucium Ore": "Union Ore",
    "Bathycite Ore": "Union Ore", "Flintstone": "Coal", "Voltstone": "Lightcrystal", "Lava Nugget": "Coal",
    "Monster Bone S": "Sm Monster Bone", "Monster Bone M": "Med Monster Bone", "Monster Bone L": "Lg Monster Bone", "Monster Keenbone": "Hrd Monster Bone",
    "Monster Hardbone": "Hrd Monster Bone", "Jumbo Bone": "Brute Bone", "Stoutbone": "Giant Bone", "Avian Finebone": "Monster Bone+", "Dragonbone Relic": "Eldr Dragon Bone",
    "Warm Pelt": "Anteka Pelt", "High-Qualty Pelt": "High Qualty Pelt", "Slagtoth Hide+": "Conga Pelt+", "Rheno Carapace": "CarapaceonBrain+", "Rugged Pleura": "Wyvern Stone",
    "B.Giggi Claw+": "Piercing Claw", "Venom Gland": "Poison Sac", "Frost Sac": "Sleep Sac", "Freezer Sac": "Pale Extract", "Omniplegia Sac": "Paralysis Sac",
    "Quality Sac": "Secret Pouch",
    # Rathian, Rathalos, Tigrex, Diablos, Nargacuga, Akantor
    "Rathian Webbing": "Rathian Scale", "Rath Talon": "Fire Wyvern Claw", "G.Rathian Spike+": "Rathian Spike+", "Rath Gleem": "FireWyvrn Marrow",
    "Tigrex Jaw": "Tigrex Skull Shl", "Tigrex Scalp": "Tigrex Fang+", "Deviljho Saliva": "Tigrex Claw+",
    "Diablos Ridge": "Diablos Spine", "Diablos Ridge+": "Diablos Thoracic", "Diablos Tailcase": "Diablos Tail", "Diablos Fang": "Blos Fang", "Diablos Marrow": "Twisted Horn",
    "Diablos Medulla": "Majestic Horn", "B.Diablos Ridge+": "Blk Blos Thracic", "B.Diab Carapace": "Black Blos Cpc",
    "Nargacuga Razor": "NargaCuttingWing", "Narga Razor+": "NargaCuttingWing", "Nargacuga Pelt": "Black Narga Pelt", "Nargacuga Pelt+": "Black Narga Pelt",
    "Nargacuga Scale": "Narga Scale+", "Narga Marrow": "Nargacuga Fang+", "Narga Medulla": "Narga Brain Stem", "Akantor Jewel": "Akantor Fang",
    # Arzuros, Qurupeco, Barroth, Volvidon
    "Arzuros Brace": "Congalala Claw", "Arzuros Brace+": "Congalala Claw+", "Arzuros Pelt": "Congalala Pelt", "Arzuros Pelt+": "Congalala Pelt+", "Arzuros Shell": "Vibrant Pelt",
    "Qurupeco Feather": "Kut-Ku Shell", "Vivid Feather": "Kut-Ku Ear", "Strange Beak": "Giant Beak", "Wonderful Beak": "Splendid Beak", "Qurupeco Scale": "Kut-Ku Scale",
    "Qurupeco Scale+": "Kut-Ku Scale+", "Qurupeco Wing": "Kut-Ku Webbing", "C.Peco Wing": "Alluring Webbing", "C.Peco Scale+": "KhezuHide-Cream",
    "Barroth Shell": "Hermitaur Shell", "Barroth Carapace": "Hermitaur Carpce", "Barroth Claw": "Hermitaur Claw", "Barroth Claw+": "Hermitaur Claw+",
    "Barroth Scalp": "Wyvern Skull Shl", "Barroth Ridge": "Ceanataur Shell", "Barroth Ridge+": "Ceanataur Carpce", "Barroth Tail": "Hermitaur Shell",
    "Volvidon Shell": "Gendrome Hide", "Volvi Carapace": "Genprey Hide+", "Volvidon Claw": "Genprey Fang", "Volvidon Claw+": "Gendrome Skull", "Volvi Rickrack": "Gendrome Tail",
    # Barioth, Duramboros, Uragaan, Agnaktor
    "Amber Tusks": "Blangonga Fang", "Amber Tusks+": "Blangonga Fang+", "Barioth Tail": "Blangonga Tail", "Barioth Shell": "Blangonga Pelt", "Barioth Carapace": "Blangonga Pelt+",
    "Barioth Spike": "Sharp Claw", "Indigo Tusks+": "Tigrex Fang+", "S.Barioth Tail": "Tigrex Tail", "S.Bari Carapace": "Tigrex Carapace",
    "Duram Tailcase": "Gravios Shell", "Duram Tailcase+": "Gravios Carapace", "Duramboros Horn": "Blood Red Horn", "Duramboros Horn+": "Top-GrdRedHorn",
    "Duram Mossplate": "Monoblos Spine", "Hard Mossplate": "MonoblosThoracic", "Duramboros Shell": "Monoblos Shell", "Duram Carapace": "MonoblosCarapace",
    "Duramboros Hump": "Gravios Skl Shl", "Duram Sacrum": "Monoblos Heart",
    "Uragaan Shell": "Basarios Shell", "Uragaan Carapace": "Basarios Carpace", "S.Uragaan Scute": "Blk Gravios Cpc",
    "Agnaktor Beak": "Rathalos Tail", "Agnaktor Tail": "Rathalos Webbing", "Agnaktor Fin": "Rathalos Shell", "Agnaktor Fin+": "Rathalos Wing", "Agnaktor Claw": "Rathalos Carpace",
    "Agnaktor Claw+": "Rathalos Scale+", "Uroktor Scale+": "Rathalos Scale+", "Scalding Pleura+": "Inferno Sac",
    "G.Agnak Beak": "Plesioth Fin", "G.Agnak Tail": "Plesioth Scale+", "G.Agnak Fin+": "Plesioth Fin+", "G.Agnak Claw+": "Grn Plsioth Fin+", "Dewy Pleura+": "Grn Plsioth Scl+",
    "Brilliant Fluid": "FireWyvern Fluid",
    # Zinogre, Jhen Mohran, Amatsu, Alatreon
    "Zinogre Shocker": "Kirin Thndr Tail", "Zinogre Shocker+": "Rajang Claw", "Zinogre Shell": "Kirin Hide", "Zinogre Carapace": "Kirin Hide+", "Zinogre Tail": "Rajang Tail",
    "Zin Electrofur": "Kirin Mane", "Zin Electrofur+": "Kirin Mane", "Zinogre Jasper": "Kirin Azure Horn",
    "Mohran Shell": "Lao-Shan's Shell", "Mohran Scale": "Lao-Shan's Scale", "Mohran Carapace": "Lao-ShanCarapace", "Mohran Brace": "Lao-Shan's Claw", "Mohran Brace+": "Lao-Shan Scale+",
    "Sturdy Fang": "Lao-Shan's Claw", "Sturdy Fang+": "Lao-Shan's Horn", "Blackcurl Horn": "Azure LaoS Horn", "Earth Dragongem": "Lao-Shan's Ruby",
    "Amatsu Horn": "Daora Horn", "Amatsu Tail": "Daora Tail", "Amatsu Patagium": "Daora Webbing", "Divine Dragongem": "Daora Jewel",
    "Alatreon Talon": "Fatalis Webbing", "Brkn Skypiercer": "Fatalis Horn", "Skypiercer": "Fatalis CrmsnHrn", "Alatreon Tail": "Fatalis CrmsnWng", "Azure Dragongem": "Fatalis Eye",
}

def translate(p3, fu):
    """{number of an item in P3: number in FU} from the two lists of names"""
    at = {}
    for i, n in enumerate(fu): at.setdefault(n, i)
    wrong = [n for n in SAME.values() if n not in at] + [n for n in SAME if n not in p3]
    if wrong: raise SystemExit(f"axe_recipes: no such items: {wrong}")
    return {i: at[SAME.get(n, n)] for i, n in enumerate(p3) if SAME.get(n, n) in at}
