# People: the cast and the parts they are made of

Pictures: `new_cast.jpg` (the twenty), `cast_parts.jpg` (every part with its name), `strangers.jpg` (thirty people mixed by lot). Code: `world/cast.h`; `#include "world/studio.h"` brings it along.

## The house style

Big paper head, small face, no nose, thick ink on the shaded side, body like a bottle, limbs like sticks. **Likeness comes only from: head outline, hair, brows and eyes, one mark on the skin, the cut and cloth of the clothes.** The first films (TAWAD) used one round head and one hair cap for nearly everybody, so mother, son and barber looked like relatives. The owner noticed. Never use `cropped()` for two people in one film, and never let the lead of a new film look like the lead of the last one.

## The twenty

| name | good for | known by |
|---|---|---|
| `paolo` | young office worker, hero, son | curtain hair, mole, ID card |
| `jun` | loud, funny co-worker | spiky hair, big ears |
| `tatay_ben` | janitor, hard-working father | walrus moustache, receding grey hair, name patch |
| `nanay_luz` | mother at home | loose low bun, flowered duster |
| `boss_victor` | cold boss, rich man | widow's peak, pencil moustache, pinstripe suit |
| `mika` | cheerful young woman | high ponytail |
| `joy` | elder sister, teacher, sweetheart | long waves |
| `trixie` | office rebel, best friend | slanted wine-red bob, big glasses, hoodie |
| `dong` | tricycle driver, uncle | mullet, stubble |
| `mang_tino` | neighbour, shop owner | bald, white clouds over the ears, belly |
| `lola_nena` | proud grandmother | white perm, red lips, pearls |
| `lolo_ambo` | thin old grandfather | white brush hair, goatee, huge ears |
| `boknoy` | naughty boy | bowl cut, plaster |
| `ningning` | schoolgirl | two braids |
| `sir_ramil` | teacher, clerk | comb-over, square glasses |
| `guard_tony` | guard, policeman | square head, moustache, badge |
| `marlon` | athlete, cheerful friend | afro, headband |
| `aling_pasing` | gossiping neighbour | hair rollers, hoops |
| `bunso` | smallest child | fountain of hair |
| `rey` | musician, artist, seaman | top knot, full beard |

The first cast is still there (`looks()` in `world/barrio.h`: jepoy, tatay, lola, driver, boy, nanay, nonoy ...). Keep it for the TAWAD series.

## Mixing somebody new

```cpp
mix("inay", {.head = "pear", .eyes = "tired", .hair = "low_bun", .tint = "salt", .marks = "wrinkles mole", .things = "hoops",
             .body = "mother", .cut = "apron", .fabric = "small_flowers", .dye = "brick", .temper = "weary", .skin = "tan"});
auto a = person(*w, "inay", {0, 0, 0});              // from now on a name like all others
Mix m = recipe("paolo"); m.tint = "silver"; m.marks = "wrinkles mole"; m.cut = "suit"; mix("paolo_old", m);   // the same person, forty years later
feel(a, "inay", 2.0, "hurt");                        // rest, joy, anger, hurt, fear: in the way of this person
auto who = crowd(8, 12, "man woman lola", {"paolo"});   // eight strangers who look like nobody else and not like paolo; same number, same people
```

A wrong name stops the scene and lists the right ones.

| field | parts |
|---|---|
| `head` (14) | round long oval thin wide square block tall rugged egg pear heart tilted baby |
| `eyes` (20) | honest funny tired motherly cold sparkling gentle clever tough bushy dainty old naughty doll small heavy lively nosy baby deep |
| `hair` (21) | curtains spikes receding low_bun slick ponytail long_waves slant_bob mullet perm brush bowl plaits buzz afro rollers fountain top_knot bald_puffs comb_over bald |
| `tint` (13) | black blue_black dark_brown brown chestnut copper plum wine blond_dye salt silver white lilac |
| `whiskers` (7) | walrus pencil chevron horseshoe goatee full_beard stubble |
| `marks` (8) | mole beauty_spot freckles blush wrinkles bags folds plaster |
| `things` (9) | round_glasses big_glasses square_glasses pearls hoops ring headband lipstick grey_temples |
| `body` (18) | slim stocky sturdy tall broad belly bony lanky plain; dress long_dress mother round_dress small_dress boxy; boy girl toddler |
| `cut` (18) | office polo_id uniform suit hoodie guard duster tee towel_tee jersey work_shirt vest blouse_skirt apron barong school shirt necktie |
| `fabric` (12) | cotton denim knit stripes pinstripe plaid flowers small_flowers dots leaves satin inabel |
| `dye` (22) | sky orange teal mustard midnight pink green indigo red white violet sand yellow olive royal mint baby_blue grape brick wine steel chocolate |
| `temper` (10) | calm sunny clown weary icy shy fiery sly nosy tender |
| `skin` (8, or "#hex") | fair light honey wheat tan brown deep dark |

People for one film live in a header next to it: `static const auto inay_ = mix("inay", {...});`

`.word` is the print on a tee or the name on a uniform, `.ears` 0 (hidden) to 1.6, `.tall` 1 = as the body is. `whiskers`, `marks` and `things` take several names at once. Big hair hides ears: `.ears = 0` with long_waves, perm, plaits, low_bun, slant_bob.

A part that is missing: add one entry to its table in `world/cast.h`; it can then be mixed with everything.

## Before filming

```bash
python3 scripts/cast.py shadow paolo tatay_ben nanay_luz
python3 scripts/cast.py faces paolo --with films/my_people.h
```

`shadow` first: somebody who cannot be named from the outline alone gets other hair or another head. Then `turn` and `faces`. Show the owner the cast page together with the script. In the street: `cookbook/new_cast.cpp`.

## The owner's rule: no two people alike

Picture: `character_variety.jpg` (the owner's own reference sheet). In every film, people who share a picture must differ in at least three of these:

- **Head:** cap, bucket hat, salakot, straw hat, headscarf, helmet, headphones, bun, pigtails, curls, bald.
- **Face:** moustache, goatee, full beard, glasses, none.
- **Body:** tall and thin, round, broad shoulders, small and bent, long skirt.
- **Clothes:** plaid, flowers, stripes, overalls, apron, jersey, barong, vest, belt and pocket, blouse over a pleated skirt, tie.
- **Skin:** Filipino tones from fair to deep brown, mixed in every crowd. One family stays close together.

Judge it by the outline: a person must be known from the shape alone. Take the ideas from the sheet, in clothes that fit the place of the story.  `world/barrio.h` has displaced grass and water (`turf`), a simulated flock of birds (`flock`), light cones (`beam`), wind (`wind`) and light through the skin (`scatter`).
