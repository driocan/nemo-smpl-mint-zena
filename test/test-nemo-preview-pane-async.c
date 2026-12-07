/* Run in an isolated D-Bus/Xvfb session with private HOME/XDG directories.
 * Include the implementation to exercise completion ordering without exposing
 * worker and generation internals as public widget API. */
#include <glib/gstdio.h>
#include <unistd.h>
#include <config.h>
#include <libnemo-private/nemo-file-private.h>
#ifdef HAVE_GSTREAMER
#include "preview-media-fixture.h"
#define gst_element_factory_make preview_media_factory_make
#endif
#include "../src/nemo-preview-pane.c"
#undef gst_element_factory_make
#ifdef HAVE_DOCUMENT_PREVIEW
#include "document-preview-fixture.h"
#endif

typedef struct {
	GAsyncReadyCallback callback;
	gboolean done;
} Completion;

static NemoPreviewPane *
new_test_pane (void)
{
	return NEMO_PREVIEW_PANE (g_object_ref_sink (nemo_preview_pane_new ()));
}

static void
completed_cb (GObject *source, GAsyncResult *result, gpointer user_data)
{
	Completion *completion = user_data;

	completion->callback (source, result, NULL);
	completion->done = TRUE;
}

static GTask *
new_test_task (NemoPreviewPane *pane, GFile *file, Completion *completion)
{
	GTask *task = g_task_new (NULL, pane->cancellable,
				 completed_cb, completion);

	g_task_set_task_data (task, pane_load_data_new (pane, file),
			     (GDestroyNotify) pane_load_data_free);
	return task;
}

static void
wait_for_completion (Completion *completion)
{
	gint64 deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;

	while (!completion->done && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_true (completion->done);
}

static GdkPixbuf *
new_test_pixbuf (void)
{
	GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 256, 256);
	gdk_pixbuf_fill (pixbuf, 0xff0000ff);
	return pixbuf;
}

static void
test_stale_thumbnail (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	GFile *file = g_file_new_for_path ("unused-preview-thumbnail");
	Completion completion = { thumbnail_ready_cb, FALSE };
	GTask *task = new_test_task (pane, file, &completion);
	GCancellable *cancel = g_object_ref (pane->cancellable);

	g_task_return_pointer (task, new_test_pixbuf (), g_object_unref);
	nemo_preview_pane_clear (pane);
	g_assert_true (g_cancellable_is_cancelled (cancel));
	wait_for_completion (&completion);
	g_assert_cmpint (gtk_image_get_storage_type (GTK_IMAGE (pane->info_icon)),
			 ==, GTK_IMAGE_EMPTY);
	g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)),
			 ==, "empty");

	g_object_unref (task);
	g_object_unref (cancel);
	g_object_unref (file);
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
}

static void
test_parent_entry (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	NemoFile *parent = nemo_file_new_parent_entry ();
	nemo_preview_pane_set_file (pane, parent);
	g_assert_null (pane->current_file);
	g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)),
	                 ==, "empty");
	nemo_file_unref (parent);
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
}

static void
test_generation_guard (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	GFile *file = g_file_new_for_path ("unused-preview-generation");
	Completion completion = { thumbnail_ready_cb, FALSE };
	GTask *task = new_test_task (pane, file, &completion);
	NemoPreviewPane *current = pane_load_get_current (task);

	g_assert_true (current == pane);
	g_object_unref (current);
	pane->generation++;
	g_assert_false (g_cancellable_is_cancelled (pane->cancellable));
	g_assert_null (pane_load_get_current (task));
	g_task_return_pointer (task, new_test_pixbuf (), g_object_unref);
	wait_for_completion (&completion);
	g_assert_cmpint (gtk_image_get_storage_type (GTK_IMAGE (pane->info_icon)),
			 ==, GTK_IMAGE_EMPTY);

	g_object_unref (task);
	g_object_unref (file);
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
}

static void
test_destroy_pending (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	NemoPreviewPane *weak_pane = pane;
	GFile *file = g_file_new_for_path ("unused-preview-destroy");
	Completion completion = { thumbnail_ready_cb, FALSE };
	GTask *task = new_test_task (pane, file, &completion);
	GCancellable *cancel = g_object_ref (pane->cancellable);

	g_object_add_weak_pointer (G_OBJECT (pane), (gpointer *) &weak_pane);
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_assert_true (pane->destroyed);
	g_assert_true (g_cancellable_is_cancelled (cancel));
	g_assert_null (pane_load_get_current (task));
	nemo_preview_pane_clear (pane);
	nemo_preview_pane_set_file (pane, NULL);
	nemo_preview_pane_toggle_details (pane);
	nemo_preview_pane_toggle_mute (pane);
	nemo_preview_pane_toggle_play (pane);
	g_object_run_dispose (G_OBJECT (pane));
	g_object_run_dispose (G_OBJECT (pane));
	g_object_unref (pane);
	g_assert_null (weak_pane);

	g_task_return_pointer (task, new_test_pixbuf (), g_object_unref);
	wait_for_completion (&completion);
	g_object_unref (task);
	g_object_unref (cancel);
	g_object_unref (file);
}

static void
test_thumbnail_worker (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	GFile *file = g_file_new_for_path ("pane-test-thumbnail.png");
	GdkPixbuf *pixbuf = new_test_pixbuf ();
	GError *error = NULL;
	Completion completion = { thumbnail_ready_cb, FALSE };
	GTask *task = new_test_task (pane, file, &completion);

	g_assert_true (gdk_pixbuf_save (pixbuf, "pane-test-thumbnail.png", "png",
				       &error, NULL));
	g_assert_no_error (error);
	g_object_unref (pixbuf);
	nemo_preview_run_task (task, thumbnail_worker);
	wait_for_completion (&completion);
	pixbuf = gtk_image_get_pixbuf (GTK_IMAGE (pane->info_icon));
	g_assert_nonnull (pixbuf);
	g_assert_cmpint (gdk_pixbuf_get_width (pixbuf), ==, 128);
	g_assert_cmpint (gdk_pixbuf_get_height (pixbuf), ==, 128);

	g_assert_cmpint (g_remove ("pane-test-thumbnail.png"), ==, 0);
	g_object_unref (task);
	g_object_unref (file);
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
}

/* Metadata/GPS ordering and cache regressions live in test-nemo-preview-details.
 * The pane must own exactly one shared widget and tear it down with itself. */
static void
test_details_ownership (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	NemoPreviewDetails *weak_details = pane->details;
	GFile *file = g_file_new_for_path ("unused-preview-details");

	g_assert_true (NEMO_IS_PREVIEW_DETAILS (pane->details));
	g_object_add_weak_pointer (G_OBJECT (pane->details), (gpointer *) &weak_details);
	nemo_preview_details_set_file (pane->details, file);
	nemo_preview_pane_clear (pane);
	g_assert_false (gtk_widget_get_visible (pane->details_scroll));
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
	g_assert_null (weak_details);
	g_object_unref (file);
}

static void
document_file_ready (NemoFile *file, gpointer data)
{
	*(gboolean *) data = TRUE;
}

static void
paged_file_loaded (NemoPagedViewer *viewer, GError *error, gpointer data)
{
	g_assert_no_error (error);
	*(gboolean *) data = TRUE;
}

static void
test_hex_fallback (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
	GtkWidget *entry = gtk_entry_new ();
	GFile *location = g_file_new_for_path ("unknown.bin");
	NemoFile *file;
	gboolean ready = FALSE, loaded = FALSE;
	const char bytes[] = { 0, 1, 2, 3, (char) 0xff, (char) 0xfe };

	g_assert_true (g_file_set_contents ("unknown.bin", bytes, sizeof bytes, NULL));
	file = nemo_file_get (location);
	nemo_file_call_when_ready (file, NEMO_FILE_ATTRIBUTE_INFO, document_file_ready, &ready);
	gint64 deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
	while (!ready && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_true (ready);
	gtk_container_add (GTK_CONTAINER (window), box);
	gtk_box_pack_start (GTK_BOX (box), entry, FALSE, FALSE, 0);
	gtk_box_pack_start (GTK_BOX (box), GTK_WIDGET (pane), TRUE, TRUE, 0);
	gtk_widget_show_all (window);
	gtk_widget_grab_focus (entry);
	g_signal_connect (pane->paged_viewer, "load-finished", G_CALLBACK (paged_file_loaded), &loaded);
	nemo_preview_pane_set_file (pane, file);
	g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)), ==, "text");
	g_assert_cmpint (nemo_paged_viewer_get_mode (pane->paged_viewer), ==, NEMO_VIEWER_MODE_HEX);
	deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
	while (!loaded && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_true (loaded);
	g_assert_true (gtk_window_get_focus (GTK_WINDOW (window)) == entry);
	g_assert_true (nemo_preview_pane_scroll_page (pane, TRUE));
	g_signal_handlers_disconnect_by_data (pane->paged_viewer, &loaded);
	gtk_widget_destroy (window);
	g_object_unref (pane);
	nemo_file_unref (file);
	g_object_unref (location);
	g_assert_cmpint (g_remove ("unknown.bin"), ==, 0);
}

static NemoFile *
load_test_file (const char *path)
{
	g_autoptr (GFile) location = g_file_new_for_path (path);
	NemoFile *file = nemo_file_get (location);
	gboolean ready = FALSE;
	nemo_file_call_when_ready (file, NEMO_FILE_ATTRIBUTE_INFO, document_file_ready, &ready);
	gint64 deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
	while (!ready && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_true (ready);
	return file;
}

static void
test_text_and_icon_routing (void)
{
	const struct {
		const char *name;
		const char *contents;
		gssize length;
		guint mode;
		const char *page;
	} cases[] = {
		{ "notes.TXT", "some plain text\n", -1, 0700, "text" },
		{ "script.SH", "#!/bin/sh\necho hello\n", -1, 0600, "info" },
		{ "empty.zip", "PK\005\006" "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", 22, 0600, "info" },
	};

	NemoPreviewPane *pane = new_test_pane ();
	for (guint i = 0; i < G_N_ELEMENTS (cases); i++) {
		g_assert_true (g_file_set_contents (cases[i].name, cases[i].contents, cases[i].length, NULL));
		g_assert_cmpint (g_chmod (cases[i].name, cases[i].mode), ==, 0);
		NemoFile *file = load_test_file (cases[i].name);
		nemo_preview_pane_set_file (pane, file);
		g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)), ==, cases[i].page);
		if (g_str_equal (cases[i].page, "text"))
			g_assert_cmpint (nemo_paged_viewer_get_mode (pane->paged_viewer), ==, NEMO_VIEWER_MODE_TEXT);
		else {
			file_changed_cb (file, pane);
			g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)), ==, "info");
			g_assert_cmpint (gtk_image_get_storage_type (GTK_IMAGE (pane->info_icon)), ==, GTK_IMAGE_GICON);
		}
		nemo_preview_pane_clear (pane);
		nemo_file_unref (file);
		g_assert_cmpint (g_remove (cases[i].name), ==, 0);
	}
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
}

static void
test_directory_size_settles (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	GFile *location = g_file_new_for_path ("pane-folder");
	NemoFile *file;
	gboolean ready = FALSE;
	gint64 deadline;
	goffset size;

	g_assert_cmpint (g_mkdir ("pane-folder", 0700), ==, 0);
	g_assert_true (g_file_set_contents ("pane-folder/data", "contents", -1, NULL));
	file = nemo_file_get (location);
	nemo_file_call_when_ready (file, NEMO_FILE_ATTRIBUTE_INFO, document_file_ready, &ready);
	deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
	while (!ready && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_true (ready);
	nemo_preview_pane_set_file (pane, file);
	while (nemo_file_get_deep_counts (file, NULL, NULL, NULL, NULL, &size, TRUE)
	       != NEMO_REQUEST_DONE && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_cmpint (size, ==, strlen ("contents"));

	/* Completion emits changed; refreshing details must not start an
	 * endless cycle of new scans and changed notifications. */
	for (guint pass = 0; pass < 2; pass++) {
		guint64 generation = pane->generation;
		deadline = g_get_monotonic_time () + G_TIME_SPAN_SECOND;
		while (g_get_monotonic_time () < deadline) {
			g_main_context_iteration (NULL, FALSE);
			g_usleep (1000);
		}
		if (pass == 1)
			g_assert_cmpuint (pane->generation, ==, generation);
	}
	g_assert_cmpint (nemo_file_get_deep_counts (file, NULL, NULL, NULL, NULL, &size, TRUE),
			 ==, NEMO_REQUEST_DONE);
	g_assert_cmpint (size, ==, strlen ("contents"));
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
	nemo_file_unref (file);
	g_object_unref (location);
	g_assert_cmpint (g_remove ("pane-folder/data"), ==, 0);
	g_assert_cmpint (g_rmdir ("pane-folder"), ==, 0);
}

#ifdef HAVE_DOCUMENT_PREVIEW
static void
test_rich_document_pane (void)
{
	gboolean sandbox = document_sandbox_available ();
	char *directory = g_dir_make_tmp ("nemo-pane-document-XXXXXX", NULL);
	char *path = g_build_filename (directory, "book.md", NULL);
	GString *contents = g_string_new ("# Native right-pane preview\n\n");
	for (guint i = 0; i < 60; i++)
		g_string_append_printf (contents, "## Section %u\n\n"
			"This document is rendered in the right preview pane without taking focus.\n\n", i);
	g_assert_true (g_file_set_contents (path, contents->str, contents->len, NULL));
	g_string_free (contents, TRUE);
	GFile *location = g_file_new_for_path (path);
	NemoFile *file = nemo_file_get (location);
	gboolean ready = FALSE;
	nemo_file_call_when_ready (file, NEMO_FILE_ATTRIBUTE_INFO, document_file_ready, &ready);
	gint64 deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
	while (!ready && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_true (ready);
	NemoPreviewPane *pane = new_test_pane ();
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
	GtkWidget *entry = gtk_entry_new ();
	gtk_container_add (GTK_CONTAINER (window), box);
	gtk_box_pack_start (GTK_BOX (box), entry, FALSE, FALSE, 0);
	gtk_box_pack_start (GTK_BOX (box), GTK_WIDGET (pane), TRUE, TRUE, 0);
	gtk_window_set_default_size (GTK_WINDOW (window), 800, 600);
	gtk_widget_show_all (window);
	gtk_widget_grab_focus (entry);
	DocumentResult result = { 0 };
	g_signal_connect (pane->document_viewer, "load-finished", G_CALLBACK (document_finished_cb), &result);
	nemo_preview_pane_set_file (pane, file);
	g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)), ==, "document");
	deadline = g_get_monotonic_time () + 20 * G_TIME_SPAN_SECOND;
	while (!result.finished && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_true (result.finished);
	g_assert_true (gtk_window_get_focus (GTK_WINDOW (window)) == entry);
	if (sandbox) {
		g_assert_no_error (result.error);
		g_assert_cmpuint (nemo_document_viewer_get_page_count (pane->document_viewer), >, 1);
		GdkEventKey page = { .type = GDK_KEY_PRESS, .keyval = GDK_KEY_Page_Down };
		g_assert_true (nemo_preview_pane_handle_key_event (pane, &page));
		g_assert_true (pane->current_file == file);
	} else {
		g_assert_nonnull (result.error);
		g_assert_cmpuint (nemo_document_viewer_get_page_count (pane->document_viewer), ==, 0);
	}
	g_signal_handlers_disconnect_by_data (pane->document_viewer, &result);
	g_clear_error (&result.error);
	nemo_preview_pane_clear (pane);
	g_assert_cmpuint (nemo_document_viewer_get_page_count (pane->document_viewer), ==, 0);
	g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)), ==, "empty");
	gtk_widget_destroy (window);
	g_object_unref (pane);
	nemo_file_unref (file);
	g_object_unref (location);
	g_assert_cmpint (g_remove (path), ==, 0);
	g_assert_cmpint (g_rmdir (directory), ==, 0);
	g_free (path);
	g_free (directory);
}
#endif

#ifdef HAVE_GSTREAMER
static GThread *test_main_thread;

static void
wait_for_media (NemoPreviewPane *pane)
{
	gint64 deadline = g_get_monotonic_time () + 10 * G_TIME_SPAN_SECOND;
	while (pane->pipeline != NULL &&
	       (!pane->video_ready || pane->frame_surface == NULL) &&
	       g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
}

static void
test_video_poster_at_40_percent (void)
{
	g_autofree char *path = preview_media_encode_fixture (
		"concat name=clip ! videoconvert ! vp8enc deadline=1 keyframe-max-dist=1 "
		"! webmmux ! filesink name=output "
		"videotestsrc num-buffers=7 pattern=red "
		"! video/x-raw,width=96,height=64,framerate=5/1 ! clip. "
		"videotestsrc num-buffers=4 pattern=blue "
		"! video/x-raw,width=96,height=64,framerate=5/1 ! clip. "
		"videotestsrc num-buffers=9 pattern=green "
		"! video/x-raw,width=96,height=64,framerate=5/1 ! clip.", "webm");
	NemoFile *file = load_test_file (path);
	NemoPreviewPane *pane = new_test_pane ();
	g_autoptr (GdkPixbuf) red = new_test_pixbuf ();
	g_assert_true (gdk_pixbuf_save (red, "cached-poster.png", "png", NULL, NULL));
	g_clear_pointer (&file->details->thumbnail_path, g_free);
	file->details->thumbnail_path = g_canonicalize_filename ("cached-poster.png", NULL);

	nemo_preview_pane_set_file (pane, file);
	g_assert_nonnull (pane->pipeline);
	g_assert_null (pane->video_poster);
	g_autoptr (GCancellable) artwork = g_object_ref (pane->media_artwork_cancel);
	file_changed_cb (file, pane);
	nemo_preview_pane_set_file (pane, file);
	g_assert_true (pane->media_artwork_cancel == artwork);
	g_assert_false (g_cancellable_is_cancelled (artwork));
	gint64 deadline = g_get_monotonic_time () + 12 * G_TIME_SPAN_SECOND;
	while (pane->video_poster == NULL && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_nonnull (pane->video_poster);
	const guchar *pixel = gdk_pixbuf_read_pixels (pane->video_poster);
	g_assert_cmpuint (pixel[2], >, 200);
	g_assert_cmpuint (pixel[0], <, 50);
	g_assert_cmpuint (pixel[1], <, 50);

	wait_for_media (pane);
	g_assert_true (pane->video_ready);
	play_pause_clicked_cb (GTK_BUTTON (pane->play_btn), pane);
	g_assert_null (pane->video_poster);
	g_assert_true (g_cancellable_is_cancelled (artwork));
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
	nemo_file_unref (file);
	g_assert_cmpint (g_unlink ("cached-poster.png"), ==, 0);
	g_assert_cmpint (g_unlink (path), ==, 0);
}

static void
test_video_poster_cache_fallback (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	g_autoptr (GFile) location = g_file_new_for_path ("absent-video.webm");
	Completion completed = { video_poster_ready_cb, FALSE };
	g_autoptr (GTask) task = new_test_task (pane, location, &completed);
	PaneLoadData *data = g_task_get_task_data (task);
	g_autoptr (GdkPixbuf) image = new_test_pixbuf ();

	g_assert_true (gdk_pixbuf_save (image, "fallback-poster.png", "png", NULL, NULL));
	data->poster_fallback = g_file_new_for_path ("fallback-poster.png");
	nemo_preview_run_task (task, video_poster_worker);
	wait_for_completion (&completed);
	g_assert_nonnull (pane->video_poster);
	g_assert_cmpuint (gdk_pixbuf_read_pixels (pane->video_poster)[0], ==, 255);

	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
	g_assert_cmpint (g_unlink ("fallback-poster.png"), ==, 0);
}

static void
test_embedded_mp3_cover (void)
{
	g_autoptr (GdkPixbuf) cover = new_test_pixbuf ();
	const char *path = "with-cover.mp3";
	g_assert_true (gdk_pixbuf_save (cover, "cover.png", "png", NULL, NULL));

	g_autoptr (GError) error = NULL;
	g_autoptr (GSubprocess) fixture = g_subprocess_new (
		G_SUBPROCESS_FLAGS_NONE, &error, "/usr/bin/ffmpeg", "-v", "error", "-nostdin",
		"-f", "lavfi", "-i", "anullsrc=r=44100:cl=mono", "-i", "cover.png",
		"-map", "0:a:0", "-map", "1:v:0", "-c:a", "libmp3lame", "-c:v", "copy",
		"-t", "1", "-id3v2_version", "3", "-metadata:s:v", "comment=Cover (front)",
		path, NULL);
	g_assert_no_error (error);
	g_assert_true (g_subprocess_wait_check (fixture, NULL, &error));
	g_assert_no_error (error);
	g_assert_cmpint (g_unlink ("cover.png"), ==, 0);
	NemoFile *file = load_test_file (path);
	NemoPreviewPane *pane = new_test_pane ();

	nemo_preview_pane_set_file (pane, file);
	g_assert_true (pane->media_is_audio);
	gint64 deadline = g_get_monotonic_time () + 8 * G_TIME_SPAN_SECOND;
	while (pane->audio_cover_displayed < AUDIO_COVER_EMBEDDED_IMAGE && pane->pipeline != NULL &&
	       g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_cmpuint (pane->audio_cover_displayed, ==, AUDIO_COVER_EMBEDDED_IMAGE);
	GdkPixbuf *pixbuf = gtk_image_get_pixbuf (GTK_IMAGE (pane->audio_icon));
	g_assert_nonnull (pixbuf);
	g_assert_cmpint (gdk_pixbuf_get_width (pixbuf), ==, 128);
	g_assert_cmpuint (gdk_pixbuf_read_pixels (pixbuf)[0], ==, 255);
	nemo_preview_pane_clear (pane);
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
	nemo_file_unref (file);
	g_assert_cmpint (g_unlink (path), ==, 0);
}

static void
test_long_webm (void)
{
	g_autofree char *path = preview_media_fixture (3840, 2160);
	GFile *location = g_file_new_for_path (path);
	NemoFile *file = nemo_file_get (location);

	for (int cycle = 0; cycle < 8; cycle++) {
		NemoPreviewPane *pane = new_test_pane ();
		load_media_preview (pane, file, FALSE);
		wait_for_media (pane);
		g_assert_nonnull (pane->pipeline);
		g_assert_true (pane->video_ready);
		g_assert_nonnull (pane->frame_surface);
		g_assert_cmpuint (pane->media_load_timeout_id, ==, 0);
		g_assert_cmpint (pane->video_width, ==, 1920);
		g_assert_cmpint (pane->video_height, ==, 1080);
		gint64 duration = -1;
		g_assert_true (gst_element_query_duration (pane->pipeline, GST_FORMAT_TIME, &duration));
		g_assert_cmpint (duration, >=, 5400 * GST_SECOND);
		gpointer weak_pipeline = pane->pipeline;
		g_object_add_weak_pointer (G_OBJECT (pane->pipeline), &weak_pipeline);
		gtk_widget_destroy (GTK_WIDGET (pane));
		g_assert_null (pane->frame_surface);
		g_assert_cmpuint (pane->media_load_timeout_id, ==, 0);
		g_object_unref (pane);
		gint64 deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
		while (weak_pipeline != NULL && g_get_monotonic_time () < deadline) {
			g_main_context_iteration (NULL, FALSE);
			g_usleep (1000);
		}
		g_assert_null (weak_pipeline);
	}
	nemo_file_unref (file);
	g_object_unref (location);
	g_assert_cmpint (g_unlink (path), ==, 0);
}

static void
test_missing_video (void)
{
	g_autofree char *path = preview_media_fixture (128, 72);
	GFile *location = g_file_new_for_path (path);
	NemoFile *file = nemo_file_get (location);
	GPtrArray *ranks = preview_disable_video_decoders ();
	NemoPreviewPane *pane = new_test_pane ();
	load_media_preview (pane, file, FALSE);
	wait_for_media (pane);
	g_assert_null (pane->pipeline);
	g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)), ==, "info");
	g_assert_nonnull (strstr (gtk_label_get_text (GTK_LABEL (pane->info_error_label)), "VP8"));
	g_assert_true (gtk_widget_get_visible (pane->info_error_label));
	g_assert_cmpuint (pane->media_load_timeout_id, ==, 0);
	g_ptr_array_unref (ranks);
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
	nemo_file_unref (file);
	g_object_unref (location);
	g_assert_cmpint (g_unlink (path), ==, 0);
}

static void
test_loading_timeout (void)
{
	NemoPreviewPane *pane = new_test_pane ();
	pane->pipeline = gst_pipeline_new (NULL);
	pane->media_load_timeout_id = g_timeout_add (1, media_load_timed_out, pane);
	gint64 deadline = g_get_monotonic_time () + G_TIME_SPAN_SECOND;
	while (pane->pipeline != NULL && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_null (pane->pipeline);
	g_assert_cmpuint (pane->media_load_timeout_id, ==, 0);
	g_assert_cmpstr (gtk_stack_get_visible_child_name (GTK_STACK (pane->stack)), ==, "info");
	g_assert_nonnull (strstr (gtk_label_get_text (GTK_LABEL (pane->info_error_label)), "timed out"));
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
}

static void
test_audio_only (void)
{
	g_autofree char *path = preview_media_fixture (0, 0);
	GFile *location = g_file_new_for_path (path);
	NemoFile *file = nemo_file_get (location);
	NemoPreviewPane *pane = new_test_pane ();
	load_media_preview (pane, file, TRUE);
	gint64 deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
	while ((!pane->video_ready || pane->media_load_timeout_id != 0) &&
	       pane->pipeline != NULL && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_true (pane->video_ready);
	g_assert_nonnull (pane->pipeline);
	g_assert_null (pane->frame_surface);
	g_assert_cmpuint (pane->media_load_timeout_id, ==, 0);
	load_media_preview (pane, file, FALSE);
	wait_for_media (pane);
	g_assert_null (pane->pipeline);
	g_assert_nonnull (strstr (gtk_label_get_text (GTK_LABEL (pane->info_error_label)), "video stream"));
	g_assert_cmpuint (pane->media_load_timeout_id, ==, 0);
	gtk_widget_destroy (GTK_WIDGET (pane));
	g_object_unref (pane);
	nemo_file_unref (file);
	g_object_unref (location);
	g_assert_cmpint (g_unlink (path), ==, 0);
}

static void
test_video_sample_ready_cb (GObject *widget, GstSample *sample)
{
	g_assert_true (g_thread_self () == test_main_thread);
	video_sample_ready_cb (widget, sample);
}

static void
test_media_frame_lifetime (void)
{
	NemoPreviewPane *pane;
	NemoPreviewPane *weak_pane;
	GstElement *pipeline, *source, *sink;
	GstCaps *caps;
	GstBuffer *buffer;
	GstFlowReturn flow;
	GstState state;
	gint64 deadline;

	source = gst_element_factory_make ("appsrc", NULL);
	sink = gst_element_factory_make ("appsink", NULL);
	if (source == NULL || sink == NULL) {
		g_clear_object (&source);
		g_clear_object (&sink);
		g_test_skip ("GStreamer appsrc/appsink plugins are unavailable");
		return;
	}

	pane = new_test_pane ();
	weak_pane = pane;
	g_object_add_weak_pointer (G_OBJECT (pane), (gpointer *) &weak_pane);
	pipeline = gst_pipeline_new ("pane-frame-test");
	gst_bin_add_many (GST_BIN (pipeline), source, sink, NULL);
	g_assert_true (gst_element_link (source, sink));
	g_object_set (sink, "sync", FALSE, "async", FALSE, NULL);
	caps = gst_caps_new_simple ("video/x-raw",
				   "format", G_TYPE_STRING, "BGRx",
				   "width", G_TYPE_INT, 2,
				   "height", G_TYPE_INT, 2,
				   "framerate", GST_TYPE_FRACTION, 1, 1,
				   NULL);
	g_object_set (source, "caps", caps, "format", GST_FORMAT_TIME, NULL);
	gst_caps_unref (caps);
	pane->pipeline = gst_object_ref (pipeline);
	test_main_thread = g_thread_self ();
	pane->video_frames = nemo_preview_media_connect_sink (
		sink, G_OBJECT (pane), test_video_sample_ready_cb);
	g_assert_true (request_video_state (pane, GST_STATE_PLAYING));
	buffer = gst_buffer_new_allocate (NULL, 16, NULL);
	gst_buffer_memset (buffer, 0, 0x44, 16);
	GST_BUFFER_PTS (buffer) = 0;
	GST_BUFFER_DURATION (buffer) = GST_SECOND;
	g_signal_emit_by_name (source, "push-buffer", buffer, &flow);
	gst_buffer_unref (buffer);
	g_assert_cmpint (flow, ==, GST_FLOW_OK);

	deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
	while (pane->frame_surface == NULL && g_get_monotonic_time () < deadline) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
	}
	g_assert_nonnull (pane->frame_surface);
	g_assert_cmpint (pane->video_width, ==, 2);
	g_assert_cmpint (pane->video_height, ==, 2);

	gtk_widget_destroy (GTK_WIDGET (pane));
	g_assert_null (pane->video_frames);
	g_assert_null (pane->frame_surface);
	g_object_run_dispose (G_OBJECT (pane));
	g_object_unref (pane);
	g_assert_null (weak_pane);

	do {
		g_main_context_iteration (NULL, FALSE);
		gst_element_get_state (pipeline, &state, NULL, 0);
		if (state == GST_STATE_NULL)
			break;
		g_usleep (1000);
	} while (g_get_monotonic_time () < deadline);
	g_assert_cmpint (state, ==, GST_STATE_NULL);
	gst_object_unref (pipeline);
}
#endif

int
main (int argc, char **argv)
{
	char *scratch;
	char *cwd;
	int result;

	if (g_strcmp0 (g_getenv ("NEMO_TEST_ISOLATED"), "1") != 0) {
		g_printerr ("Run this test through test/run-isolated-regression.py\n");
		return 77;
	}
	g_setenv ("GDK_BACKEND", "x11", TRUE);
	g_unsetenv ("WAYLAND_DISPLAY");
	g_unsetenv ("AT_SPI_BUS_ADDRESS");
	g_unsetenv ("DBUS_STARTER_ADDRESS");
	g_setenv ("GIO_USE_VFS", "local", TRUE);
	g_setenv ("NO_AT_BRIDGE", "1", TRUE);
	g_setenv ("GSETTINGS_BACKEND", "memory", TRUE);
	gtk_test_init (&argc, &argv, NULL);
	g_assert_cmpstr (gdk_display_get_name (gdk_display_get_default ()), ==, g_getenv ("DISPLAY"));
	g_test_message ("GTK display: %s", gdk_display_get_name (gdk_display_get_default ()));
#ifdef HAVE_GSTREAMER
	gst_init (&argc, &argv);
#endif
	cwd = g_get_current_dir ();
	scratch = g_strdup_printf ("pane-test-data-%u", (guint) getpid ());
	g_assert_cmpint (g_mkdir (scratch, 0700), ==, 0);
	g_assert_cmpint (g_chdir (scratch), ==, 0);
	g_test_add_func ("/preview-pane/stale-thumbnail", test_stale_thumbnail);
	g_test_add_func ("/preview-pane/navigation-only-parent", test_parent_entry);
	g_test_add_func ("/preview-pane/generation", test_generation_guard);
	g_test_add_func ("/preview-pane/destroy-pending", test_destroy_pending);
	g_test_add_func ("/preview-pane/thumbnail-worker", test_thumbnail_worker);
	g_test_add_func ("/preview-pane/details-ownership", test_details_ownership);
	g_test_add_func ("/preview-pane/hex-fallback", test_hex_fallback);
	g_test_add_func ("/preview-pane/text-and-icon-routing", test_text_and_icon_routing);
	g_test_add_func ("/preview-pane/directory-size-settles", test_directory_size_settles);
#ifdef HAVE_DOCUMENT_PREVIEW
	g_test_add_func ("/preview-pane/rich-document", test_rich_document_pane);
#endif
#ifdef HAVE_GSTREAMER
	g_test_add_func ("/preview-pane/media-frame-lifetime", test_media_frame_lifetime);
	g_test_add_func ("/preview-pane/video-poster-at-40-percent", test_video_poster_at_40_percent);
	g_test_add_func ("/preview-pane/video-poster-cache-fallback", test_video_poster_cache_fallback);
	g_test_add_func ("/preview-pane/embedded-mp3-cover", test_embedded_mp3_cover);
	g_test_add_func ("/preview-pane/media-long-4k-webm", test_long_webm);
	g_test_add_func ("/preview-pane/media-missing-video-decoder", test_missing_video);
	g_test_add_func ("/preview-pane/media-loading-timeout", test_loading_timeout);
	g_test_add_func ("/preview-pane/media-audio-only", test_audio_only);
#endif
	result = g_test_run ();
	g_assert_cmpint (g_chdir (cwd), ==, 0);
	g_assert_cmpint (g_rmdir (scratch), ==, 0);
	g_free (scratch);
	g_free (cwd);
	return result;
}
