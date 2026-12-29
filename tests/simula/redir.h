/* CMS has no < and >: the files, as arguments */
static int redir(int argc, char **argv) {
    if (argc > 1 && !freopen(argv[1], "r", stdin)) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 28; }
    if (argc > 2 && !freopen(argv[2], "w", stdout)) { fprintf(stderr, "Cannot write %s\n", argv[2]); return 28; }
    return 0;
}
