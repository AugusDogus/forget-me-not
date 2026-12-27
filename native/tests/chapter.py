"""Play through marriage and reload the family's diary. Pass --all to finish the story."""

import argparse
import sys
import tempfile
from pathlib import Path

import child
import diary
import hybrids
import morning
import tomb
from new_game import check_frames, replay_card
from pad import A, IDLE, RIGHT, UP, runs

FACE_DIARY = ((6, UP), (10, IDLE))
CONFIRM = ((2, A), (15, IDLE))
WAIT = ((215, IDLE),)
SAVE_FAMILY = ((100, IDLE),) + FACE_DIARY + morning.SAVE
ROUTE = (
    *morning.SUMMER, *FACE_DIARY,
    # Wait for the midnight scene to finish before opening the diary again.
    *morning.SLEEP_SIX_HOURS * 68, *WAIT, *morning.SLEEP_SIX_HOURS * 48,
    # Confirm the proposal, wedding, and naming screens.
    *CONFIRM * 1080, *SAVE_FAMILY,
)


def verify_later_chapters(executable: str, disc: str, path: Path, card: Path, load: str) -> None:
    # The shorter pause after waking keeps the player at the diary. Each new
    # chapter needs one longer pause after the 19th sleep for the midnight scene.
    sleep = morning.SLEEP_SIX_HOURS[:-1] + ((355, IDLE),)
    first_year = sleep * 19 + WAIT + sleep * 136 + WAIT + morning.SAVE
    next_year = sleep * 160 + WAIT + morning.SAVE

    def opening(confirmations: int) -> tuple[tuple[int, str], ...]:
        return sleep * 4 + CONFIRM * confirmations + SAVE_FAMILY

    def checkpoint(ticks: int, chapter: int, route: tuple[tuple[int, str], ...],
                   events: dict[int, dict[str, int | float]] | None = None) -> None:
        # Continue from the preceding diary in a fresh game process.
        path.write_text(load + runs(route))
        end = 1466 + sum(frames for frames, _ in route)
        check_frames(replay_card(executable, disc, path, card), {
            1385: dict(scene=6, room=3, ticks=ticks, spouse=2),
            **(events or {}),
            end: dict(scene=6, room=3, chapter=chapter, status=0, spouse=2, partner=3),
        })
        diary.check_transfer(card / "GYWEE9.awlcard", path.with_name(f"chapter-{chapter + 1}-{ticks}.gci"))

    # Rain delays the autumn cat visit until the 85th wake-up. Spend one
    # extra in-game minute at the diary to keep the next year's wake times.
    visit = (sleep * 85 + CONFIRM * 111 + WAIT + FACE_DIARY +
             sleep * 95 + WAIT + ((30, IDLE),) + morning.SAVE)
    checkpoint(34744360, 1, visit, {
        42685: dict(ticks=52113000, event=-1, status=0),
        45270: dict(ticks=53193000, event=324, status=1),
        46464: dict(scene=40, event=324, status=1),
        47286: dict(scene=6, event=324, status=0),
    })
    checkpoint(73719300, 1, sleep * 135 + WAIT + morning.SAVE)
    checkpoint(102884700, 2, opening(238), {
        3392: dict(event=52, status=1, chapter=1),
        5019: dict(event=101, status=1, chapter=2),
        7578: dict(event=101, status=0),
    })
    checkpoint(103861740, 2, first_year, {11271: dict(scene=39, ticks=108000000)})
    checkpoint(137436300, 2, next_year)
    checkpoint(172001700, 2, next_year)
    checkpoint(206567100, 3, opening(215), {
        3392: dict(event=102, status=1, chapter=2),
        4407: dict(event=151, status=1, chapter=3),
        7187: dict(event=151, status=0),
    })
    checkpoint(207541740, 3, first_year)
    checkpoint(241116300, 3, next_year)
    checkpoint(275681700, 4, opening(330), {
        3392: dict(event=152, status=1, chapter=3),
        5849: dict(event=201, status=1, chapter=4),
        9143: dict(event=201, status=0),
    })
    checkpoint(276661720, 4, first_year)
    checkpoint(310236300, 5, opening(205), {
        3392: dict(event=202, status=1, chapter=4),
        4807: dict(event=251, status=1, chapter=5),
        7005: dict(event=251, status=0),
    })
    checkpoint(311221980, 5, first_year)

    # Let the credits finish, then use Continue without restarting the process.
    image = card / "GYWEE9.awlcard"
    saved = image.read_bytes()
    ending = sleep * 4 + CONFIRM * 484 + ((12300, IDLE),)
    path.write_text(load + runs(ending) + load + runs(((20, RIGHT), (30, IDLE))))
    check_frames(replay_card(executable, disc, path, card), {
        1385: dict(scene=6, room=3, ticks=344796900, chapter=5, spouse=2, partner=3),
        3392: dict(event=252, status=1, ticks=345599400),
        8104: dict(scene=6, room=13, event=252, status=1),
        11762: dict(event=252, status=0),
        11765: dict(scene=45, ticks=345600000),
        23329: dict(scene=45, next=1),
        23330: dict(scene=1, next=42),
        24062: dict(scene=42, next=-1),
        25447: dict(scene=6, room=3, ticks=344796900, chapter=5, spouse=2, partner=3),
        25528: dict(scene=6, room=3, ticks=344797900, x=-1),
        25578: dict(scene=6, room=3, ticks=344798900, x=2.59975696, z=-6.32084322),
    })
    if image.read_bytes() != saved:
        sys.exit("Finishing the story changed the card without saving")


def verify(executable: str, disc: str, all_chapters: bool = False) -> None:
    with tempfile.TemporaryDirectory() as work:
        path = Path(work) / "chapter.tape"
        card = Path(work) / "card"
        path.write_text(morning.tape())
        check_frames(replay_card(executable, disc, path, card), {
            14523: dict(scene=6, chapter=0, spouse=-1, partner=0, shelf_feather=0),
        })
        load = Path(__file__).with_name("continue.tape").read_text()
        path.write_text(load + runs(ROUTE))
        affection = dict(affection0=10, affection1=18, affection2=0)
        family = dict(chapter=1, spouse=2, partner=3, shelf_feather=0)
        check_frames(replay_card(executable, disc, path, card), {
            1714: dict(scene=28, **affection),
            33020: dict(event=31, status=0, shelf_feather=1, **affection),
            114356: dict(event=3, chapter=0, partner=0, ticks=34559400),
            116196: dict(event=30, partner=3, spouse=-1, **affection),
            116235: dict(event=5, status=1, shelf_feather=1),
            125217: dict(event=51, status=1, **family),
            130050: dict(scene=40, event=51, **family),
            132911: dict(scene=6, room=3, event=51, status=0, **family),
            133256: dict(scene=31, ticks=34744360),
            134013: dict(scene=6, room=3, **family),
        })
        family_card = diary.check_transfer(card / "GYWEE9.awlcard", path.with_name("family.gci"))
        path.write_text(load)
        check_frames(replay_card(executable, disc, path, family_card), {
            1385: dict(scene=6, room=3, ticks=34744360, **family, **affection),
            1466: dict(scene=6, room=3, ticks=34745360, status=0, **family),
        })
        image = card / "GYWEE9.awlcard"
        saved = image.read_bytes()
        for action, route, check in (
            ("Carrying the child", child.ROUTE, child.verify),
            ("Visiting Galen", tomb.ROUTE, tomb.verify),
        ):
            path.write_text(load + runs(route))
            check(replay_card(executable, disc, path, card))
            if image.read_bytes() != saved:
                sys.exit(f"{action} changed the diary without saving")
        hybrids.verify(executable, disc, path, card)
        if all_chapters:
            verify_later_chapters(executable, disc, path, card, load)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable")
    parser.add_argument("disc")
    parser.add_argument("--all", action="store_true", help="continue through all six chapters")
    args = parser.parse_args()
    verify(args.executable, args.disc, args.all)
