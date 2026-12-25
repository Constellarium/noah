package org.noah.arcturus;

import android.Manifest;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;

import java.io.File;

import org.libsdl.app.SDLActivity;

/**
 * NOAH's Android entry point: SDL's activity, plus a request for access to
 * shared storage so the game can read /storage/emulated/0/Arcturus (where
 * Termux, USB and file managers can put the user's Arcturus files).
 *
 * Native code (src/main.cpp) picks the data directory and shows a
 * Retry/Quit dialog if data.pak cannot be found yet.
 */
public class NoahActivity extends SDLActivity {
    private static final int REQUEST_STORAGE = 1;

    @Override
    protected String[] getLibraries() {
        return new String[] { "avutil", "swresample", "swscale", "avcodec", "avformat", "SDL3", "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestStorageAccessIfNeeded();
    }

    private void requestStorageAccessIfNeeded() {
        // Game files in the app's own directory need no permission.
        File appDir = getExternalFilesDir(null);
        if (appDir != null && new File(appDir, "data.pak").exists()) {
            return;
        }

        if (Build.VERSION.SDK_INT >= 30) {
            // Android 11+: reading and writing (saves) arbitrary files in
            // shared storage needs "All files access".
            if (Environment.isExternalStorageManager()) {
                return;
            }
            try {
                Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                                           Uri.parse("package:" + getPackageName()));
                startActivity(intent);
            } catch (Exception e) {
                try {
                    startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                } catch (Exception ignored) {
                    // No settings screen for it; the native dialog explains
                    // the app-directory alternative.
                }
            }
        } else if (Build.VERSION.SDK_INT >= 23) {
            // Android 6-10: classic runtime permissions (Android 10 also
            // relies on requestLegacyExternalStorage in the manifest).
            if (checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE)
                    != PackageManager.PERMISSION_GRANTED) {
                requestPermissions(new String[] {
                    Manifest.permission.READ_EXTERNAL_STORAGE,
                    Manifest.permission.WRITE_EXTERNAL_STORAGE,
                }, REQUEST_STORAGE);
            }
        }
    }
}
