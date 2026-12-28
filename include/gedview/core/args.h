/* Parsing des arguments de la ligne de commande gedview. */
#ifndef GEDVIEW_CORE_ARGS_H
#define GEDVIEW_CORE_ARGS_H

/* Analyse argv et extrait le code de langue forcé (option -l) et le chemin GEDCOM.
   Retourne 0 en cas de succès, 1 si l'usage est incorrect (gedcom_path reste NULL). */
int gedview_parse_args(int argc, char **argv, const char **forced, const char **gedcom_path);

#endif
