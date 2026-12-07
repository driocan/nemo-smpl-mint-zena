#include <gtk/gtk.h>
#include <glib/gstdio.h>
#include <libnemo-private/nemo-directory.h>
#include <libnemo-private/nemo-file.h>
#include <libnemo-private/nemo-global-preferences.h>

static void
done_loading (NemoDirectory *directory, guint *loads)
{
    (*loads)++;
}

static void
wait_for_load (NemoDirectory *directory, guint *loads, guint expected, const char *name)
{
    gint64 deadline = g_get_monotonic_time () + 10 * G_TIME_SPAN_SECOND;
    while (*loads < expected && g_get_monotonic_time () < deadline) {
        g_main_context_iteration (NULL, FALSE);
        g_usleep (1000);
    }
    g_assert_cmpuint (*loads, ==, expected);
    GList *files = nemo_directory_get_file_list (directory);
    g_assert_cmpuint (g_list_length (files), ==, 1);
    g_autofree char *filename = nemo_file_get_name (files->data);
    g_assert_cmpstr (filename, ==, name);
    nemo_file_list_free (files);
}

int
main (int argc, char **argv)
{
    gtk_init (&argc, &argv);
    nemo_global_preferences_init ();

    g_autofree char *root = g_dir_make_tmp ("nemo-directory-regression-XXXXXX", NULL);
    g_assert_nonnull (root);
    g_autofree char *original = g_build_filename (root, "original.txt", NULL);
    g_autofree char *replacement = g_build_filename (root, "replacement.txt", NULL);
    g_assert_true (g_file_set_contents (original, "fixture", -1, NULL));
    g_autoptr (GFile) location = g_file_new_for_path (root);
    NemoDirectory *directory = nemo_directory_get (location);

    guint loads = 0;
    g_signal_connect (directory, "done-loading", G_CALLBACK (done_loading), &loads);
    nemo_directory_file_monitor_add (directory, &loads, TRUE,
                                     NEMO_FILE_ATTRIBUTE_INFO, NULL, NULL);
    wait_for_load (directory, &loads, 1, "original.txt");
    g_assert_cmpint (g_rename (original, replacement), ==, 0);
    nemo_directory_force_reload (directory);
    wait_for_load (directory, &loads, 2, "replacement.txt");

    nemo_directory_file_monitor_remove (directory, &loads);
    nemo_directory_unref (directory);
    g_assert_cmpint (g_remove (replacement), ==, 0);
    g_assert_cmpint (g_rmdir (root), ==, 0);
    return 0;
}
