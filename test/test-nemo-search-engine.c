#include <gtk/gtk.h>
#include <glib/gstdio.h>
#include <libnemo-private/nemo-global-preferences.h>
#include <libnemo-private/nemo-search-engine.h>

typedef struct {
    const char *expected_uri;
    guint matches;
    gboolean finished;
} SearchResult;

static void
hits_added (NemoSearchEngine *engine, GList *hits, SearchResult *result)
{
    for (GList *item = hits; item != NULL; item = item->next) {
        FileSearchResult *hit = item->data;
        g_assert_cmpstr (hit->uri, ==, result->expected_uri);
        result->matches++;
    }
}

static void
search_finished (NemoSearchEngine *engine, SearchResult *result)
{
    result->finished = TRUE;
}

static void
search_error (NemoSearchEngine *engine, const char *message, gpointer data)
{
    g_error ("Search failed: %s", message);
}

int
main (int argc, char **argv)
{
    gtk_init (&argc, &argv);
    nemo_global_preferences_init ();

    g_autofree char *root = g_dir_make_tmp ("nemo-search-regression-XXXXXX", NULL);
    g_assert_nonnull (root);
    g_autofree char *match = g_build_filename (root, "find-this.txt", NULL);
    g_autofree char *other = g_build_filename (root, "ignore-this.txt", NULL);
    g_assert_true (g_file_set_contents (match, "match", -1, NULL));
    g_assert_true (g_file_set_contents (other, "other", -1, NULL));

    g_autofree char *root_uri = g_filename_to_uri (root, NULL, NULL);
    g_autofree char *match_uri = g_filename_to_uri (match, NULL, NULL);
    SearchResult result = { .expected_uri = match_uri };

    NemoQuery *query = nemo_query_new ();
    nemo_query_set_location (query, root_uri);
    nemo_query_set_file_pattern (query, "find-this");
    NemoSearchEngine *engine = nemo_search_engine_new ();
    g_signal_connect (engine, "hits-added", G_CALLBACK (hits_added), &result);
    g_signal_connect (engine, "finished", G_CALLBACK (search_finished), &result);
    g_signal_connect (engine, "error", G_CALLBACK (search_error), NULL);
    nemo_search_engine_set_query (engine, query);
    g_object_unref (query);
    nemo_search_engine_start (engine);

    gint64 deadline = g_get_monotonic_time () + 10 * G_TIME_SPAN_SECOND;
    while (!result.finished && g_get_monotonic_time () < deadline) {
        g_main_context_iteration (NULL, FALSE);
        g_usleep (1000);
    }
    g_assert_true (result.finished);
    g_assert_cmpuint (result.matches, ==, 1);

    g_object_unref (engine);
    g_assert_cmpint (g_remove (match), ==, 0);
    g_assert_cmpint (g_remove (other), ==, 0);
    g_assert_cmpint (g_rmdir (root), ==, 0);
    return 0;
}
