"""Exercise AppRun with a stand-in player, no desktop session and a private user profile."""

import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ID = "org.forget-me-not.hmawl"


class MenuTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.app = self.root / "Farm Gear"
        self.app.mkdir()
        self.launcher = self.app / "AppRun"
        self.data = self.root / "User Data"
        self.entry = self.data / "applications" / f"{ID}.desktop"
        self.icon = self.data / "icons/hicolor/32x32/apps" / f"{ID}.png"
        self.large_icon = self.data / "icons/hicolor/256x256/apps" / f"{ID}.png"
        self.env = dict(PATH=os.environ["PATH"], HOME=str(self.root), XDG_DATA_HOME=str(self.data),
                        XDG_RUNTIME_DIR=str(self.root), DBUS_SESSION_BUS_ADDRESS=f"unix:path={self.root}/no-bus")
        shutil.copy2(HERE / "AppRun", self.launcher)
        shutil.copy2(HERE / self.entry.name, self.app)
        shutil.copy2(HERE.parents[2] / "assets/Forget-Me-Not.png", self.app / f"{ID}-32.png")
        shutil.copy2(HERE.parents[2] / "assets/Forget-Me-Not-256.png", self.app / self.large_icon.name)
        player = self.app / "hmawl"
        player.write_text('#!/bin/sh\nprintf "%s\\n" "$PWD" "$APPIMAGE" "$@"\n')
        player.chmod(0o755)

    def run_app(self, *args, success=True):
        result = subprocess.run([self.launcher, *args], cwd=self.root, env=self.env,
                                text=True, capture_output=True, timeout=10)
        self.assertEqual(result.returncode == 0, success, result.stderr)
        return result.stdout.splitlines()

    def test_normal_launch_and_help_leave_the_menu_alone(self):
        self.env.update(APPIMAGE=str(self.app / "hmawl"), APPDIR=str(self.root))
        args = ["--iso", "relative path/game.iso", "--card", "My card"]
        self.assertEqual(self.run_app(*args), [str(self.root), "", *args])
        help_text = "\n".join(self.run_app("--help"))
        for option in ("--help", "--add-to-menu", "--remove-from-menu"):
            self.assertIn(option, help_text)
        self.assertFalse(self.data.exists())

    def test_add_move_update_and_remove_preserve_player_data(self):
        card = self.data / "forget-me-not/GYWEE9.awlcard"
        card.parent.mkdir(parents=True)
        card.write_bytes(b"private")
        # Earlier releases installed only the small icon.
        self.icon.parent.mkdir(parents=True)
        shutil.copy2(self.app / f"{ID}-32.png", self.icon)
        self.env.update(APPIMAGE=str(self.app / "hmawl"), APPDIR=str(self.root))
        for folder in (self.app, self.root / "Another folder"):
            if folder != self.app:
                self.app.rename(folder)
                self.launcher = folder / "AppRun"
            self.run_app("--add-to-menu")
            entry = self.entry.read_text().splitlines()
            self.assertIn(f'Exec="{self.launcher}" %f', entry)
            self.assertIn(f"Icon={ID}", entry)
            self.assertIn(f"StartupWMClass={ID}", entry)
            self.assertEqual(self.icon.read_bytes(), (folder / f"{ID}-32.png").read_bytes())
            self.assertEqual(self.large_icon.read_bytes(), (folder / self.large_icon.name).read_bytes())
        for _ in range(2):
            self.run_app("--remove-from-menu")
            self.assertFalse(self.icon.exists())
            self.assertFalse(self.large_icon.exists())
            self.assertFalse(self.entry.exists())
        self.assertEqual(card.read_bytes(), b"private")

    def test_appimage_uses_the_persistent_path_and_default_data_home(self):
        image = self.root / "My Farm.AppImage"
        shutil.copy2(self.app / "hmawl", image)
        self.env.update(APPIMAGE=str(image), APPDIR=str(self.app))
        del self.env["XDG_DATA_HOME"]
        self.assertEqual(self.run_app("--choose-disc")[1:], [str(image), "--choose-disc"])
        self.run_app("--add-to-menu")
        entry = self.root / ".local/share/applications" / self.entry.name
        self.assertIn(f'Exec="{image}" %f', entry.read_text().splitlines())
        self.run_app("--remove-from-menu")
        self.assertFalse(entry.exists())

    def test_unrelated_launcher_and_icon_are_preserved(self):
        for path in (self.entry, self.icon, self.large_icon):
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("unrelated")
            for action in ("--add-to-menu", "--remove-from-menu"):
                self.run_app(action, success=False)
                self.assertEqual(path.read_text(), "unrelated")
            path.unlink()

    def test_registration_refuses_links_and_invalid_paths(self):
        self.entry.parent.mkdir(parents=True)
        self.entry.symlink_to(self.root / "other")
        self.run_app("--add-to-menu", success=False)
        self.run_app("--remove-from-menu", success=False)
        self.assertTrue(self.entry.is_symlink())
        self.assertFalse(self.icon.exists())
        self.entry.unlink()
        self.launcher = self.app.rename(self.root / "broken\nname") / "AppRun"
        self.run_app("--add-to-menu", success=False)
        self.assertFalse(self.entry.exists())
        self.assertFalse(self.icon.exists())

    @unittest.skipUnless(shutil.which("gio"), "GIO is needed to launch a desktop entry")
    def test_desktop_escaping(self):
        folder = self.app.rename(self.root / "A \"quoted\" $farm = 100% \\ test ' %f `")
        self.launcher = folder / "AppRun"
        self.run_app("--add-to-menu")
        if shutil.which("desktop-file-validate"):
            subprocess.run(["desktop-file-validate", self.entry], env=self.env, check=True)
        disc = self.root / "A disc image.iso"
        disc.touch()
        result = subprocess.run(["gio", "launch", self.entry, disc], env=self.env, cwd=self.root,
                                text=True, capture_output=True, timeout=10)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(), [str(self.root), "", str(disc)])


if __name__ == "__main__":
    unittest.main()
