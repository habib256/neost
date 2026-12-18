package net.gistlabs.neost;

import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.net.Uri;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

import org.libsdl.app.SDLActivity;

/**
 * Activité de NeoST : presque tout le travail est natif. Cette classe déclare
 * l'ordre de chargement des bibliothèques — « SDL2 » d'abord (elle porte le pont
 * JNI), puis « neost » (notre frontend, cf. src/android/main_android.cpp et la
 * branche if(ANDROID) du CMakeLists racine) — et ouvre le sélecteur de fichiers du
 * système pour la ROM du clavier.
 */
public class NeoSTActivity extends SDLActivity {
    private static final String TAG = "NeoST";
    private static final int PICK_KEYBOARD_ROM = 0x6301;
    // Une image plus longue est de toute façon refusée (4 096 octets attendus) : on n'en
    // copie pas davantage, pour qu'un mauvais choix (un film…) ne remplisse pas le stockage.
    private static final int MAX_COPY = 8192;

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "neost" };
    }

    /**
     * Appelée par le natif (requestKbdRomPicker) depuis le thread de SDL_main : le
     * sélecteur s'ouvre sur le thread de l'interface. ACTION_OPEN_DOCUMENT ne demande
     * aucune permission ; le fichier n'est lu qu'une fois, puis copié dans le stockage
     * privé de l'application.
     */
    public void pickKeyboardRom() {
        runOnUiThread(() -> {
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("*/*");
            try {
                startActivityForResult(i, PICK_KEYBOARD_ROM);
            } catch (ActivityNotFoundException e) {
                Log.e(TAG, "no document picker on this device");
            }
        });
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != PICK_KEYBOARD_ROM || resultCode != RESULT_OK || data == null || data.getData() == null)
            return;
        final Uri uri = data.getData();
        new Thread(() -> copyKeyboardRom(uri), "neost-kbd-rom").start();
    }

    /**
     * Copie le fichier choisi sous files/data/ikbd.rom.new (le dossier de prepareData),
     * par un fichier .part renommé : la boucle native ne voit jamais une copie à moitié
     * écrite. C'est elle qui reconnaît la ROM (taille et empreinte) et la garde, ou la
     * refuse et l'efface.
     */
    private void copyKeyboardRom(Uri uri) {
        File dir = new File(getFilesDir(), "data");
        File part = new File(dir, "ikbd.rom.part");
        File done = new File(dir, "ikbd.rom.new");
        try (InputStream in = getContentResolver().openInputStream(uri);
             OutputStream out = new FileOutputStream(part)) {
            if (in == null) throw new java.io.IOException("no stream");
            byte[] buf = new byte[MAX_COPY];
            int total = 0;
            int n;
            while (total < MAX_COPY && (n = in.read(buf, total, MAX_COPY - total)) > 0) total += n;
            out.write(buf, 0, total);
        } catch (Exception e) {
            Log.e(TAG, "keyboard ROM not copied: " + e);
            part.delete();
            return;
        }
        if (!part.renameTo(done)) {
            Log.e(TAG, "keyboard ROM not copied: rename failed");
            part.delete();
        }
    }
}
