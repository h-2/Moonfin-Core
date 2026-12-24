// Opens a WebKitGTK web view, loads the URI given as the first argument and
// exits 0 once it has loaded, 1 if loading failed, the certificate was not
// trusted, or nothing happened within 60 seconds.
//
// CI runs it inside the AppImage's environment, on distros that have no
// WebKit of their own, to check that the bundled WebKit finds its helper
// programs and its injected bundle and can make TLS connections. See
// launch-appimage.sh.
#include <webkit2/webkit2.h>

static int status = 1;
static gboolean failed = FALSE;

static void on_load_changed(WebKitWebView *view, WebKitLoadEvent event, gpointer data)
{
    // load-changed reports FINISHED after load-failed too.
    if (event == WEBKIT_LOAD_FINISHED && !failed) {
        g_print("webkit-probe: loaded %s\n", webkit_web_view_get_uri(view));
        status = 0;
        gtk_main_quit();
    }
}

static gboolean on_load_failed(WebKitWebView *view, WebKitLoadEvent event, gchar *uri,
                               GError *error, gpointer data)
{
    g_printerr("webkit-probe: loading %s failed: %s\n", uri, error->message);
    failed = TRUE;
    gtk_main_quit();
    return TRUE;
}

static gboolean on_tls_errors(WebKitWebView *view, gchar *uri, GTlsCertificate *certificate,
                              GTlsCertificateFlags errors, gpointer data)
{
    g_printerr("webkit-probe: the certificate of %s was not trusted (GTlsCertificateFlags 0x%x)\n",
               uri, errors);
    failed = TRUE;
    gtk_main_quit();
    return TRUE;
}

static void on_web_process_terminated(WebKitWebView *view, WebKitWebProcessTerminationReason reason,
                                      gpointer data)
{
    g_printerr("webkit-probe: the web process terminated (reason %d)\n", reason);
    failed = TRUE;
    gtk_main_quit();
}

static gboolean on_timeout(gpointer data)
{
    g_printerr("webkit-probe: nothing loaded within 60 seconds\n");
    gtk_main_quit();
    return G_SOURCE_REMOVE;
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    GtkWidget *view = webkit_web_view_new();
    gtk_container_add(GTK_CONTAINER(window), view);
    g_signal_connect(view, "load-changed", G_CALLBACK(on_load_changed), NULL);
    g_signal_connect(view, "load-failed", G_CALLBACK(on_load_failed), NULL);
    g_signal_connect(view, "load-failed-with-tls-errors", G_CALLBACK(on_tls_errors), NULL);
    g_signal_connect(view, "web-process-terminated", G_CALLBACK(on_web_process_terminated), NULL);
    gtk_widget_show_all(window);

    webkit_web_view_load_uri(WEBKIT_WEB_VIEW(view), argc > 1 ? argv[1] : "https://example.com/");
    g_timeout_add_seconds(60, on_timeout, NULL);
    gtk_main();
    return status;
}
