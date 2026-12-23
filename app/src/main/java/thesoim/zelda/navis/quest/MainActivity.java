package thesoim.zelda.navis.quest;

import android.os.Build;
import android.os.Bundle;
import android.view.DisplayCutout;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

/**
 * Zelda Navi's Quest - Android port (The Soim).
 * Starts the SDL2 runtime that runs the original game (libmain.so) and publishes the display
 * cut-out (notch) insets to the native code.
 */
public class MainActivity extends SDLActivity {

    // left, top, right, bottom in pixels; written on the UI thread, read by the native thread
    private static volatile int[] safeInsets = new int[] { 0, 0, 0, 0 };

    @Override
    protected String[] getLibraries() {
        // SDL2_image and SDL2_mixer are linked statically into libmain.so
        return new String[] { "SDL2", "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        final View decor = getWindow().getDecorView();
        decor.setOnApplyWindowInsetsListener(new View.OnApplyWindowInsetsListener() {
            @Override
            public WindowInsets onApplyWindowInsets(View v, WindowInsets insets) {
                updateInsets(insets);
                return v.onApplyWindowInsets(insets);
            }
        });
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus && Build.VERSION.SDK_INT >= 23) {
            WindowInsets wi = getWindow().getDecorView().getRootWindowInsets();
            if (wi != null) {
                updateInsets(wi);
            }
        }
    }

    private static void updateInsets(WindowInsets insets) {
        int[] r = new int[] { 0, 0, 0, 0 };
        if (Build.VERSION.SDK_INT >= 28) {
            DisplayCutout dc = insets.getDisplayCutout();
            if (dc != null) {
                r[0] = dc.getSafeInsetLeft();
                r[1] = dc.getSafeInsetTop();
                r[2] = dc.getSafeInsetRight();
                r[3] = dc.getSafeInsetBottom();
            }
        }
        safeInsets = r;
    }

    /** Called from native code (PortDisplay.cpp) through JNI. */
    public int[] getSafeInsets() {
        return safeInsets;
    }
}
