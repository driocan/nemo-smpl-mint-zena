#include "test.h"
#include <glib/gstdio.h>
#include <libnemo-private/nemo-global-preferences.h>

#include <libnemo-private/nemo-file-operations.h>
#include <libnemo-private/nemo-progress-info.h>
#include <libnemo-private/nemo-progress-info-manager.h>

static void
copy_done (GHashTable *debuting_uris, 
           gboolean success,
           gpointer data)
{
	g_print ("Copy done\n");
}

static void
changed_cb (NemoProgressInfo *info,
	    gpointer data)
{
	g_print ("Changed: %s -- %s\n",
		 nemo_progress_info_get_status (info),
		 nemo_progress_info_get_details (info));
}

static void
progress_changed_cb (NemoProgressInfo *info,
		     gpointer data)
{
	g_print ("Progress changed: %f\n",
		 nemo_progress_info_get_progress (info));
}

static void
finished_cb (NemoProgressInfo *info,
	     gpointer data)
{
	g_print ("Finished\n");
	gtk_main_quit ();
}

typedef struct {
    gboolean done;
    gboolean success;
} CopyResult;

static void
copy_fixture_done (GHashTable *debuting_uris, gboolean success, gpointer data)
{
    CopyResult *result = data;
    result->success = success;
    result->done = TRUE;
}

static int
copy_regression (int argc, char **argv)
{
    gtk_init (&argc, &argv);
    nemo_global_preferences_init ();
    g_autofree char *root = g_strdup ("nemo-copy-regression-XXXXXX");
    g_assert_nonnull (g_mkdtemp (root));
    g_autofree char *input = g_build_filename (root, "payload.txt", NULL);
    g_autofree char *outdir = g_build_filename (root, "output", NULL);
    g_autofree char *output = g_build_filename (outdir, "payload.txt", NULL);
    g_assert_cmpint (g_mkdir (outdir, 0700), ==, 0);
    g_assert_true (g_file_set_contents (input, "copy fixture", -1, NULL));

    g_autoptr (GFile) source = g_file_new_for_path (input);
    g_autoptr (GFile) dest = g_file_new_for_path (outdir);
    GList sources = { .data = source };
    CopyResult result = { 0 };
    nemo_file_operations_copy (&sources, NULL, dest, NULL, copy_fixture_done, &result);
    gint64 deadline = g_get_monotonic_time () + 10 * G_TIME_SPAN_SECOND;
    while (!result.done && g_get_monotonic_time () < deadline) {
        g_main_context_iteration (NULL, FALSE);
        g_usleep (1000);
    }
    g_assert_true (result.done);
    g_assert_true (result.success);
    g_autofree char *contents = NULL;
    g_assert_true (g_file_get_contents (output, &contents, NULL, NULL));
    g_assert_cmpstr (contents, ==, "copy fixture");
    g_assert_true (g_file_test (input, G_FILE_TEST_IS_REGULAR));

    /* The fixture can contain Nemo's private recovery metadata. */
    const char *cleanup[] = { "/usr/bin/rm", "-rf", "--", root, NULL };
    g_autoptr (GSubprocess) remover = g_subprocess_newv (cleanup, G_SUBPROCESS_FLAGS_NONE, NULL);
    g_assert_nonnull (remover);
    g_assert_true (g_subprocess_wait_check (remover, NULL, NULL));
    return 0;
}

int 
main (int argc, char* argv[])
{
	GtkWidget *window;
	GList *sources;
	GFile *dest;
	GFile *source;
	int i;
	GList *infos;
        NemoProgressInfoManager *manager;
	NemoProgressInfo *progress_info;
	
	if (argc == 2 && g_str_equal (argv[1], "--regression"))
		return copy_regression (argc, argv);
	test_init (&argc, &argv);

	if (argc < 3) {
		g_print ("Usage test-copy <sources...> <dest dir>\n");
		return 1;
	}

	sources = NULL;
	for (i = 1; i < argc - 1; i++) {
		source = g_file_new_for_commandline_arg (argv[i]);
		sources = g_list_prepend (sources, source);
	}
	sources = g_list_reverse (sources);
	
	dest = g_file_new_for_commandline_arg (argv[i]);
	
	window = test_window_new ("copy test", 5);
	
	gtk_widget_show (window);

        manager = nemo_progress_info_manager_new ();

	nemo_file_operations_copy (sources,
				       NULL /* GArray *relative_item_points */,
				       dest,
				       GTK_WINDOW (window),
				       copy_done, NULL);
        
	infos = nemo_progress_info_manager_get_all_infos (manager);

	if (infos == NULL) {
		g_object_unref (manager);
		return 0;
	}

	progress_info = NEMO_PROGRESS_INFO (infos->data);

	g_signal_connect (progress_info, "changed", (GCallback)changed_cb, NULL);
	g_signal_connect (progress_info, "progress-changed", (GCallback)progress_changed_cb, NULL);
	g_signal_connect (progress_info, "finished", (GCallback)finished_cb, NULL);
	
	gtk_main ();

        g_object_unref (manager);
	
	return 0;
}


