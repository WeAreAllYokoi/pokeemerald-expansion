# How to make a shop that takes items

A barter shop looks like a Poké Mart, but the player pays with items instead of money. Kurt's shop in Azalea Town makes
Balls from Berries this way.

## List what's for sale

Each row is the item for sale, the item it costs, and how many of that item for each one:

```
	.align 2
MyTown_TraderOffers:
	.4byte ITEM_LOVE_BALL, ITEM_PECHA_BERRY, 1
	.4byte ITEM_RARE_CANDY, ITEM_NUGGET, 5
	bartershoplistend
```

List each item for sale once. The player can only buy one of a key item, or of a TM while TMs are reusable.

The shop writes the cost beside each item, such as "3 Pecha". If the names are too long to fit on the line, it shows only
how many, such as "×3", and the picture at the top left shows of what.

## Open it from a script

```
	bartershop MyTown_TraderOffers
	goto_if_eq VAR_RESULT, FALSE, MyTown_EventScript_BoughtNothing
	giveitem VAR_0x8004, VAR_0x8005
```

The shop takes the payment and closes. It doesn't give the item: your script does, so that it can show the item being made
or handed over first. The player has room for it in their bag.

| Variable | After the shop closes |
|---|---|
| `VAR_RESULT` | `TRUE` if the player bought something, `FALSE` if they left |
| `VAR_0x8004` | The item |
| `VAR_0x8005` | How many |

Read `VAR_0x8004` and `VAR_0x8005` before the script uses those variables for something else.

`AzaleaTown_KurtsHouse_EventScript_Kurt` in `data/maps/AzaleaTown_KurtsHouse_hns/scripts.inc` is a whole example.
