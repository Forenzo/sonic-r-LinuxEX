#include <gtk/gtk.h>
#include <glib/gstdio.h>

static GtkWidget *folder,*renderer,*aspect,*scale,*full,*unlock,*status,*play,*import_button;
static gchar *home,*prefs;
static GKeyFile *cfg;
static void say(const char *s){gtk_label_set_text(GTK_LABEL(status),s);}
static void ended(GPid pid,gint code,gpointer unused){
    (void)unused; g_spawn_close_pid(pid);
    gtk_widget_set_sensitive(play,TRUE);
    say(g_spawn_check_wait_status(code,NULL)?"Ready":"Game exited with an error. See linuxex-game.log.");
}
static gboolean copy_missing(const char *src,const char *dst,GError **err){
    if(g_file_test(src,G_FILE_TEST_IS_DIR)){
        if(g_mkdir_with_parents(dst,0755)!=0){g_set_error(err,G_FILE_ERROR,G_FILE_ERROR_FAILED,"Cannot create %s",dst);return FALSE;}
        GDir *d=g_dir_open(src,0,err); if(!d)return FALSE;
        const char *n; gboolean ok=TRUE;
        while(ok&&(n=g_dir_read_name(d))){gchar *a=g_build_filename(src,n,NULL),*b=g_build_filename(dst,n,NULL);ok=copy_missing(a,b,err);g_free(a);g_free(b);}
        g_dir_close(d);return ok;
    }
    if(g_file_test(dst,G_FILE_TEST_EXISTS))return TRUE;
    GFile *a=g_file_new_for_path(src),*b=g_file_new_for_path(dst);
    gboolean ok=g_file_copy(a,b,G_FILE_COPY_NONE,NULL,NULL,NULL,err);g_object_unref(a);g_object_unref(b);return ok;
}
static void imported(GObject *obj,GAsyncResult *result,gpointer unused){
    (void)unused;
    gchar *out=NULL,*errout=NULL;GError *err=NULL;
    gboolean ok=g_subprocess_communicate_utf8_finish(G_SUBPROCESS(obj),result,&out,&errout,&err);
    if(ok&&g_subprocess_get_successful(G_SUBPROCESS(obj))&&out){
        g_strchomp(out);
        gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(folder),out);
        say("Disc imported. Ready to play.");
    }else say(err?err->message:(errout&&*errout?errout:"Disc import failed."));
    g_clear_error(&err);g_free(out);g_free(errout);
    gtk_widget_set_sensitive(import_button,TRUE);gtk_widget_set_sensitive(play,TRUE);
}
static void import_disc(GtkButton *button,gpointer unused){
    (void)button;(void)unused;
    GtkWidget *dialog=gtk_file_chooser_dialog_new("Select Sonic R PC disc image",GTK_WINDOW(gtk_widget_get_toplevel(folder)),GTK_FILE_CHOOSER_ACTION_OPEN,"Cancel",GTK_RESPONSE_CANCEL,"Import",GTK_RESPONSE_ACCEPT,NULL);
    GtkFileFilter *filter=gtk_file_filter_new();gtk_file_filter_set_name(filter,"Disc images (CUE / ISO)");
    gtk_file_filter_add_pattern(filter,"*.[cC][uU][eE]");gtk_file_filter_add_pattern(filter,"*.[iI][sS][oO]");gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog),filter);
    gchar *image=NULL;
    if(gtk_dialog_run(GTK_DIALOG(dialog))==GTK_RESPONSE_ACCEPT)image=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);if(!image)return;
    gchar *helper=g_build_filename(home,"import_disc.py",NULL);
    gchar *library=g_build_filename(g_get_user_data_dir(),"sonic-r-linuxex","games",NULL);
    GError *err=NULL;
    GSubprocess *proc=g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&err,"python3",helper,image,library,NULL);
    if(!proc){say(err->message);g_clear_error(&err);}
    else{
        gtk_widget_set_sensitive(import_button,FALSE);gtk_widget_set_sensitive(play,FALSE);
        say("Importing disc and soundtrack…");
        g_subprocess_communicate_utf8_async(proc,NULL,NULL,imported,NULL);g_object_unref(proc);
    }
    g_free(image);g_free(helper);g_free(library);
}
static void launch(GtkButton *button,gpointer unused){
    (void)button;(void)unused;
    gchar *data=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(folder));
    if(!data){say("Select your Sonic R PC game folder.");return;}
    const char *required[]={"GENERAL","ISLAND","CITY","RUIN","FACTORY","EMERALD","AI","BIN","SOUND",NULL};
    for(int i=0;required[i];i++){
        gchar *p=g_build_filename(data,required[i],NULL);gboolean ok=g_file_test(p,G_FILE_TEST_IS_DIR);g_free(p);
        if(!ok){gchar *msg=g_strdup_printf("Missing %s folder (uppercase required).",required[i]);say(msg);g_free(msg);g_free(data);return;}
    }
    gchar *p=g_build_filename(data,"GENERAL","SONICR.BIT",NULL);
    gboolean ok=g_file_test(p,G_FILE_TEST_IS_REGULAR);g_free(p);
    if(!ok){say("Missing GENERAL/SONICR.BIT. Check game data and filename case.");g_free(data);return;}
    GError *err=NULL;
    gchar *extras=g_build_filename(home,"extras",NULL);
    if(g_file_test(extras,G_FILE_TEST_IS_DIR)&&!copy_missing(extras,data,&err)){say(err->message);g_clear_error(&err);g_free(extras);g_free(data);return;}
    g_free(extras);
    gchar *a=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(aspect)),*r=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(scale));
    gchar *json=g_strdup_printf("{\n \"aspectRatio\":\"%s\",\n \"renderScale\":\"%s\",\n \"hudSafeZone43\":true,\n \"fovMultiplier\":1.0\n}\n",a,r);
    p=g_build_filename(data,"video_config.json",NULL);ok=g_file_set_contents(p,json,-1,&err);g_free(p);g_free(json);g_free(a);g_free(r);
    if(!ok){say(err->message);g_clear_error(&err);g_free(data);return;}
    g_key_file_set_string(cfg,"Launcher","folder",data);
    GtkWidget *ws[]={renderer,aspect,scale};const char *ks[]={"renderer","aspect","scale"};
    for(int i=0;i<3;i++)g_key_file_set_integer(cfg,"Launcher",ks[i],gtk_combo_box_get_active(GTK_COMBO_BOX(ws[i])));
    gboolean f=gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(full)),u=gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(unlock));
    g_key_file_set_boolean(cfg,"Launcher","fullscreen",f);g_key_file_set_boolean(cfg,"Launcher","unlock",u);
    p=g_path_get_dirname(prefs);g_mkdir_with_parents(p,0700);g_free(p);
    if(!g_key_file_save_to_file(cfg,prefs,&err)){say(err->message);g_clear_error(&err);g_free(data);return;}
    gchar *exe=g_build_filename(home,gtk_combo_box_get_active(GTK_COMBO_BOX(renderer))==0?"sonicr-gles":"sonicr-legacy",NULL);
    gchar *log=g_build_filename(data,"linuxex-game.log",NULL);
    gchar *args[10];int n=0;
    args[n++]="/bin/sh";args[n++]="-c";args[n++]="log=$1; shift; exec \"$@\" > \"$log\" 2>&1";args[n++]="linuxex";args[n++]=log;args[n++]=exe;
    if(f)args[n++]="--fullscreen";if(u)args[n++]="--unlock";args[n++]=data;args[n]=NULL;
    GPid pid;
    if(!g_file_test(exe,G_FILE_TEST_IS_EXECUTABLE))say("Game executable missing. Extract the entire archive.");
    else if(!g_spawn_async(data,args,NULL,G_SPAWN_DO_NOT_REAP_CHILD,NULL,NULL,&pid,&err)){say(err->message);g_clear_error(&err);}
    else {gtk_widget_set_sensitive(play,FALSE);say("Game running…");g_child_watch_add(pid,ended,NULL);}
    g_free(exe);g_free(log);g_free(data);
}
static GtkWidget *combo(GtkGrid *g,int row,const char *label,const char **items,const char *key){
    GtkWidget *l=gtk_label_new(label),*w=gtk_combo_box_text_new();gtk_widget_set_halign(l,GTK_ALIGN_START);
    int count=0;while(items[count])gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(w),items[count++]);
    int v=g_key_file_get_integer(cfg,"Launcher",key,NULL);gtk_combo_box_set_active(GTK_COMBO_BOX(w),v>=0&&v<count?v:0);
    gtk_widget_set_hexpand(w,TRUE);gtk_grid_attach(g,l,0,row,1,1);gtk_grid_attach(g,w,1,row,1,1);return w;
}
int main(int argc,char **argv){
    gtk_init(&argc,&argv);gchar *self=g_file_read_link("/proc/self/exe",NULL);if(!self)return 1;
    home=g_path_get_dirname(self);g_free(self);prefs=g_build_filename(g_get_user_config_dir(),"sonic-r-linuxex","launcher.ini",NULL);
    cfg=g_key_file_new();g_key_file_load_from_file(cfg,prefs,G_KEY_FILE_NONE,NULL);
    GtkWidget *win=gtk_window_new(GTK_WINDOW_TOPLEVEL);gtk_window_set_title(GTK_WINDOW(win),"Sonic R LinuxEX");gtk_window_set_default_size(GTK_WINDOW(win),450,320);gtk_container_set_border_width(GTK_CONTAINER(win),18);g_signal_connect(win,"destroy",G_CALLBACK(gtk_main_quit),NULL);
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL,10);gtk_container_add(GTK_CONTAINER(win),box);
    gtk_box_pack_start(GTK_BOX(box),gtk_label_new("Choose your Sonic R PC game folder"),FALSE,FALSE,0);
    folder=gtk_file_chooser_button_new("Game data",GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER);
    gchar *saved=g_key_file_get_string(cfg,"Launcher","folder",NULL);if(saved){gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(folder),saved);g_free(saved);}
    gtk_box_pack_start(GTK_BOX(box),folder,FALSE,FALSE,0);
    import_button=gtk_button_new_with_label("Import PC disc (CUE / ISO)");g_signal_connect(import_button,"clicked",G_CALLBACK(import_disc),NULL);gtk_box_pack_start(GTK_BOX(box),import_button,FALSE,FALSE,0);
    GtkWidget *grid=gtk_grid_new();gtk_grid_set_row_spacing(GTK_GRID(grid),8);gtk_grid_set_column_spacing(GTK_GRID(grid),12);gtk_box_pack_start(GTK_BOX(box),grid,FALSE,FALSE,0);
    const char *rs[]={"Enhanced GLES2","Legacy OpenGL",NULL},*as[]={"auto","16:9","4:3",NULL},*ss[]={"native","720p","480p",NULL};
    renderer=combo(GTK_GRID(grid),0,"Renderer",rs,"renderer");aspect=combo(GTK_GRID(grid),1,"Aspect ratio",as,"aspect");scale=combo(GTK_GRID(grid),2,"Resolution",ss,"scale");
    full=gtk_check_button_new_with_label("Fullscreen");unlock=gtk_check_button_new_with_label("Unlock all characters and tracks");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(full),g_key_file_has_key(cfg,"Launcher","fullscreen",NULL)?g_key_file_get_boolean(cfg,"Launcher","fullscreen",NULL):TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(unlock),g_key_file_get_boolean(cfg,"Launcher","unlock",NULL));
    gtk_box_pack_start(GTK_BOX(box),full,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(box),unlock,FALSE,FALSE,0);
    status=gtk_label_new("Original PC game data required.");gtk_label_set_line_wrap(GTK_LABEL(status),TRUE);gtk_box_pack_start(GTK_BOX(box),status,TRUE,TRUE,0);
    play=gtk_button_new_with_label("Play");gtk_style_context_add_class(gtk_widget_get_style_context(play),"suggested-action");g_signal_connect(play,"clicked",G_CALLBACK(launch),NULL);gtk_box_pack_start(GTK_BOX(box),play,FALSE,FALSE,0);
    gtk_widget_show_all(win);gtk_main();return 0;
}
