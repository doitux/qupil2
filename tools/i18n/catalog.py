# -*- coding: utf-8 -*-
"""Qupil 2 string catalog.

Each entry has a stable ID (used with qsTrId()/qtTrId() in the code), clean
English (source language), French and Spanish. German is taken verbatim from
the Qupil 1.4.1 translation (ts/qupil_de.ts) via the old 1.4.1 English source
text ("old") and only technically normalized (see build.py). Entries without
"old" are new in Qupil 2 and carry their own German text.

French strings are written with plain spaces before : ? ! and inside « »;
build.py turns those into non-breaking spaces.
"""

CATALOG = []

# Endings, the same in every language (build.py applies them):
# - Commands (menu entries, buttons) have no "…" at the end; only texts for
#   something in progress and placeholders in input fields keep it.
# - Labels (above a field, in front of a value) have no ":" at the end; only
#   sentences that introduce what follows below keep it.
KEEP_ELLIPSIS = {
    "common.add_ellipsis", "note.placeholder",
    "migration.importing", "sync.in_progress", "sync.nextcloud.waiting", "sync.checking", "wifi.connecting",
}
KEEP_COLON = {
    "candidates.ensemble.found", "candidates.recital.found",
    "birthday.last_week_many", "birthday.last_week_one", "birthday.today_many", "birthday.today_one",
    "event.finish.intro", "import.csv.assign", "reminder.for_student",
}


def E(id, old=None, en=None, fr=None, es=None, de=None, pick=None, c=None,
      note=None, merged=(), src=None, email=False, code=None):
    CATALOG.append(dict(
        id=id, old=old, en=en, fr=fr, es=es, de=de, pick=pick, comment=c,
        note=note, merged=list(merged), src=src, email=email, code=code,
        num=isinstance(en, (list, tuple))))


# Strings from 1.4.1 that are intentionally not carried over to Qupil 2.
DROPPED = {
    "Qupil": "Produktname, wird nicht übersetzt",
    "Q&upil": "Produktname im Menü",
    "UTF-8": "technischer Begriff",
    "Latin-1": "technischer Begriff",
    "http://qupil.de": "URL",
    "1": "Platzhalter-Label aus dem Designer",
    "D": "Farbvorschau-Buchstabe (Einstellungen)",
    "L": "Farbvorschau-Buchstabe (Einstellungen)",
    "P": "Farbvorschau-Buchstabe (Einstellungen)",
    "&Jo": "leere Test-Aktion",
    "Einstellungen ...": "unbenutzte Aktion ohne Übersetzung",
    "Neuer Unterricht ...": "unbenutzte Aktion ohne Übersetzung",
    "sorting": "versteckte Spalte",
    "Sorting": "versteckte Spalte",
    "Ctrl+N, P": "Tastenkürzel (werden in Qupil 2 im Code definiert)",
    "Ctrl+N, L": "Tastenkürzel",
    "Ctrl+L": "Tastenkürzel",
    "Ctrl+D": "Tastenkürzel",
    "Ctrl+Shift+K": "Tastenkürzel",
    "Ctrl+Shift+F": "Tastenkürzel",
    "Ctrl+Shift+U": "Tastenkürzel",
    "Ctrl+Q": "Tastenkürzel",
    "Ctrl+M": "Tastenkürzel",
    "Ctrl+B": "Tastenkürzel",
    "Lessons: 0 - Pupils: 0 ": "Startwert, identisch mit schedule.stats",
    "Could not load Metronoms Sounds": "Metronom erzeugt Klicks in Qupil 2 selbst",
    "Error loading sound files: All sound files must have the same sample format.": "Metronom erzeugt Klicks in Qupil 2 selbst",
    "This version of Qupil uses a new format to store data. Qupil will now try to convert the old data into the new format. \nThis process may take several minutes.": "Konvertierung von Daten vor 1.0 entfällt (siehe migration.pre10)",
    "Job (Mother)": "Beruf der Eltern entfällt (Qupil 2: Notiz zu Mutter/Vater)",
    "Job (Mother):": "Beruf der Eltern entfällt (Qupil 2: Notiz zu Mutter/Vater)",
    "Job (Father)": "Beruf der Eltern entfällt (Qupil 2: Notiz zu Mutter/Vater)",
    "Job (Father):": "Beruf der Eltern entfällt (Qupil 2: Notiz zu Mutter/Vater)",
    "Convert old data - Qupil": "Konvertierung vor 1.0 entfällt",
    "Convert old data ...": "Konvertierung vor 1.0 entfällt",
    "Conversion of the old data into the new format successfully completed!": "Konvertierung vor 1.0 entfällt",
    "An error occurred while converting the old data. \nPlease contact the program author: <a href=\"mailto:fhammer@qupil.de\">fhammer@qupil.de</a> to fix this issue!": "Konvertierung vor 1.0 entfällt",
}

# ---------------------------------------------------------------- app
E("app.window_title", old="Qupil %1 - Lesson Management for Instrumental Teacher - qupil.de",
  en="Qupil %1 – Lesson management for music teachers",
  fr="Qupil %1 – Gestion des cours pour professeurs de musique",
  es="Qupil %1 – Gestión de clases para profesores de música",
  c="%1 = version number")
E("app.window_title_page",
  en="%1 – Qupil", de="%1 - Qupil", fr="%1 – Qupil", es="%1 – Qupil",
  c="Desktop window title; %1 = title of the current page or dialog.",
  note="Ersetzt das „ - Qupil“, das in 1.4.1 an jedem Dialogtitel hing")

# ---------------------------------------------------------------- common
E("common.ok", old="&OK", en="OK", fr="OK", es="Aceptar")
E("common.cancel", old="Cancel", en="Cancel", fr="Annuler", es="Cancelar")
E("common.yes", old="Yes", en="Yes", fr="Oui", es="Sí")
E("common.no", old="No", en="No", fr="Non", es="No")
E("common.save", old="&Save", en="Save", fr="Enregistrer", es="Guardar")
E("common.add", old="&Add", en="Add", fr="Ajouter", es="Añadir", merged=["Add"])
E("common.add_ellipsis", old="Add ...", en="Add…", fr="Ajouter…", es="Añadir…")
E("listeditor.hint_remove", en="Tap an entry to remove it.", de="Tippen entfernt einen Eintrag.",
  fr="Touchez une entrée pour la supprimer.", es="Toque una entrada para quitarla.")
E("listeditor.hint_reorder", en="Tap an entry to remove it, press and hold and drag to change the order.",
  de="Tippen entfernt einen Eintrag, gedrückt halten und ziehen ändert die Reihenfolge.",
  fr="Touchez une entrée pour la supprimer, maintenez-la et faites-la glisser pour changer l’ordre.",
  es="Toque una entrada para quitarla; manténgala pulsada y arrástrela para cambiar el orden.")
E("common.remove", old="&Remove", en="Remove", fr="Retirer", es="Quitar")
E("common.delete", old="Delete", en="Delete", fr="Supprimer", es="Eliminar")
E("common.edit", old="&Edit", en="Edit", fr="Modifier", es="Editar", merged=["Edit"],
  c="Used as menu title and as button label.")
E("common.print", old="&Print", en="Print", fr="Imprimer", es="Imprimir")
E("common.export_pdf", old="Export to &PDF", en="Export as PDF", fr="Exporter en PDF", es="Exportar a PDF")
E("common.export_file", old="Export File", en="Export file", fr="Exporter le fichier", es="Exportar archivo")
E("common.filter_pdf", old="PDF File (*.pdf)", en="PDF file (*.pdf)", fr="Fichier PDF (*.pdf)",
  es="Archivo PDF (*.pdf)", c="File dialog filter. Keep the pattern in parentheses unchanged.")
E("common.all", old="All", en="All", fr="Tous", es="Todos",
  c="Filter option, e.g. all lesson locations.", merged=["(code) alle"])
E("common.never", old="Never", en="Never", fr="Jamais", es="Nunca")
E("common.none", old="none", en="None", fr="Aucune", es="Ninguna",
  c="Shown when a student never took part in an ensemble.")
E("common.other", old="Other", en="Other", fr="Autre", es="Otro",
  c="Activity type.", merged=["(code) sonstiges"])
E("common.error", old="Error", en="Error", fr="Erreur", es="Error", merged=["Error - Qupil"])
E("common.dont_show_again", old="Do not show this message again.",
  en="Don’t show this message again", fr="Ne plus afficher ce message",
  es="No volver a mostrar este mensaje")
E("common.name", old="Name", en="Name", fr="Nom", es="Nombre")
E("common.description", old="Description", en="Description", fr="Description", es="Descripción", merged=["Description:"])
E("common.date", old="Date", en="Date", fr="Date", es="Fecha", merged=["Date:"])
E("common.time", old="Time", en="Time", fr="Heure", es="Hora", merged=["Time   ", "Time:"])
E("common.time_oclock", code=" Uhr", de="%1 Uhr", en="%1", fr="%1", es="%1 h",
  c="Clock time; %1 = formatted time such as 15:00. Add a unit only if your language uses one.",
  note="In 1.4.1 hartkodiert („ Uhr“ in recitaltabs.cpp)")
E("common.weekday", old="Weekday", en="Weekday", fr="Jour", es="Día de la semana", merged=["Weekday:"])
E("common.start", old="Start", en="Start", fr="Début", es="Inicio", merged=["Start:"])
E("common.end", old="End", en="End", fr="Fin", es="Fin", merged=["End:"])
E("common.duration", old="Duration", en="Duration", fr="Durée", es="Duración", merged=["Duration:"])
E("common.type", old="Type", en="Type", fr="Type", es="Tipo", merged=["Type:", "Type: "])
E("common.status", old="State", en="Status", fr="Statut", es="Estado", merged=["State:"])
E("common.location", old="Location", en="Location", fr="Lieu", es="Lugar", merged=["Location:"])
E("common.composer", old="Composer", en="Composer", fr="Compositeur", es="Compositor", merged=["Composer:"])
E("common.title", old="Title", en="Title", fr="Titre", es="Título", merged=["Title:"])
E("common.genre", old="Genre", en="Genre", fr="Genre", es="Género", merged=["Genre               ", "Genre:"])
E("common.instrument", old="Instrument", en="Instrument", fr="Instrument", es="Instrumento", merged=["Instrument:"])
E("common.instruments", old="Instruments", en="Instruments", fr="Instruments", es="Instrumentos")
E("common.size", old="Size", en="Size", fr="Taille", es="Tamaño",
  c="Instrument size, e.g. 3/4.", merged=["Size:"])
E("common.count", old="Number", en="Count", fr="Nombre", es="Cantidad")
E("common.note", old="Note", en="Note", fr="Note", es="Nota", c="A lesson note (text), not a musical note.")
E("common.notes", old="Notes", en="Notes", fr="Notes", es="Notas", merged=["Notes:"])
E("common.student", old="Pupil", en="Student", fr="Élève", es="Alumno", merged=["&Pupil", "Pupil:"])
E("common.lesson", old="Lesson", en="Lesson", fr="Cours", es="Clase", merged=["&Lesson", "Lesson:"])
E("common.lesson_notes", old="&Lesson Notes", en="Lesson notes", fr="Notes de cours",
  es="Notas de clase", merged=["Lesson notes"])
E("common.pieces", old="&Music Pieces", en="Pieces", fr="Morceaux", es="Obras",
  merged=["Music Pieces", "Music pieces"], c="Pieces of music a student works on.")
E("common.piece", old="&Music Piece", en="Piece", fr="Morceau", es="Obra")
E("common.activities", old="Activities", en="Activities", fr="Activités", es="Actividades",
  merged=["&Activities"])
E("common.event", old="Event", en="Event", fr="Événement", es="Evento", merged=["&Event"])
E("common.events", old="Events", en="Events", fr="Événements", es="Eventos")
E("common.archive", old="&Archive", en="Archive", fr="Archives", es="Archivo")
E("common.first_name", old="First name", en="First name", fr="Prénom", es="Nombre",
  merged=["First Name", "First Name:"], c="Also used to detect matching columns in imported CSV files.")
E("common.last_name", old="Last name", en="Last name", fr="Nom", es="Apellidos",
  merged=["Last Name", "Last Name:"], c="Also used to detect matching columns in imported CSV files.")
E("common.address", old="Address", en="Address", fr="Adresse", es="Dirección", merged=["Address:"])
E("common.birthday", old="Birthday", en="Date of birth", fr="Date de naissance",
  es="Fecha de nacimiento", c="Also used to detect matching columns in imported CSV files.", merged=["Birthday:"])
E("common.street", old="Street", en="Street", fr="Rue", es="Calle", merged=["Street:"])
E("common.zip", old="Zip Code", en="ZIP code", fr="Code postal", es="Código postal", merged=["Zip Code:"])
E("common.city", old="City", en="City", fr="Ville", es="Ciudad", merged=["City:"])
E("common.phone", old="Phone", en="Phone", fr="Téléphone", es="Teléfono", merged=["Phone:"])
E("common.mobile", old="Mobile", en="Mobile", fr="Portable", es="Móvil", merged=["Mobile:"])
E("common.email", old="E-Mail", en="Email", fr="E-mail", es="Correo electrónico", merged=["E-Mail:"])
E("common.age_years", old="Years", src="%n year(s)",
  en=["%n year", "%n years"], de=["%n Jahr", "%n Jahre"],
  fr=["%n an", "%n ans"], es=["%n año", "%n años"],
  c="Age or duration in years.",
  note="1.4.1: Zahl + „Jahre“; jetzt mit Einzahl für 1")
E("common.duration_months", old="1 month", src="%n month(s)",
  en=["%n month", "%n months"], de=["%n Monat", "%n Monate"],
  fr=["%n mois", "%n mois"], es=["%n mes", "%n meses"],
  merged=["2 months", "3 months", "4 months", "6 months", "9 months", "12 months",
          "18 months", "24 months"],
  c="Used for the personal recital interval (1, 2, 3, 4, 6, 9, 12, 18, 24 months).",
  note="Die neun festen Einträge „1 Monat“ … „24 Monate“ als ein Pluraleintrag")
E("common.unit.min", old="Min.", en="min", fr="min", es="min", merged=[" Min."],
  c="Abbreviation for minutes, shown after a number.")
E("common.unit.minutes", old=" Minutes", en="minutes", fr="minutes", es="minutos")
E("common.unit.cm", old=" cm", en="cm", fr="cm", es="cm")
E("common.irregular", old="Irregular", en="Irregular", fr="Irrégulier", es="Irregular",
  merged=["irregular"], pick="Unregelmäßig",
  c="Used like a weekday for lessons without a fixed time.",
  note="1.4.1 hatte zusätzlich ein kleingeschriebenes „unregelmäßig“ im Stundenplan-Dokument")
E("common.from_to", old="from", en="from %1 to %2", de="vom %1 bis %2",
  fr="du %1 au %2", es="del %1 al %2", merged=["to"], c="%1, %2 = dates",
  note="Aus den Fragmenten „vom“ und „bis“ zusammengesetzt")
E("common.since", old="since", en="since %1", de="seit %1", fr="depuis le %1", es="desde el %1",
  c="%1 = date", note="Fragment „seit“ mit Platzhalter")
E("common.total_paren", old="total", en="(%1 in total)", de="(gesamt %1)", fr="(%1 au total)",
  es="(%1 en total)", c="%1 = a duration such as '7 years'",
  note="Fragment „gesamt“ mit Platzhalter")

# ---------------------------------------------------------------- weekdays
E("weekday.monday", old="Monday", en="Monday", fr="Lundi", es="Lunes")
E("weekday.tuesday", old="Tuesday", en="Tuesday", fr="Mardi", es="Martes")
E("weekday.wednesday", old="Wednesday", en="Wednesday", fr="Mercredi", es="Miércoles")
E("weekday.thursday", old="Thursday", en="Thursday", fr="Jeudi", es="Jueves")
E("weekday.friday", old="Friday", en="Friday", fr="Vendredi", es="Viernes")
E("weekday.saturday", old="Saturday", en="Saturday", fr="Samedi", es="Sábado")
E("weekday.sunday", old="Sunday", en="Sunday", fr="Dimanche", es="Domingo")

# ---------------------------------------------------------------- desktop menus
E("menu.new", old="&New ...", en="New…", fr="Nouveau…", es="Nuevo…")
E("menu.document", old="&Document", en="Document", fr="Document", es="Documento")
E("menu.tools", old="&Tools", en="Tools", fr="Outils", es="Herramientas")
E("menu.extras", old="&Extras", en="Extras", fr="Extras", es="Extras")
E("menu.quit", old="&Quit", en="Quit", fr="Quitter", es="Salir")
E("menu.configure", old="&Configure Qupil ...", en="Settings…", fr="Paramètres…", es="Ajustes…")
E("menu.event_manager", old="&Event Manager ...", en="Event manager…",
  fr="Gestionnaire d’événements…", es="Gestor de eventos…")
E("menu.instrument_manager", old="&Instrument manager ...", en="Instrument manager…",
  fr="Gestionnaire d’instruments…", es="Gestor de instrumentos…")
E("menu.library", old="&Music Library ...", en="Sheet music library…",
  fr="Bibliothèque de partitions…", es="Biblioteca de partituras…")
E("menu.about", old="&About Qupil ...", en="About Qupil…", fr="À propos de Qupil…", es="Acerca de Qupil…")
E("menu.metronome", old="&Metronome / Tuner ...", en="Metronome / tuning…",
  fr="Métronome / accordage…", es="Metrónomo / afinación…")
E("menu.reminders", old="&Reminder ...", en="Reminders…", fr="Rappels…", es="Recordatorios…")
E("menu.birthdays", old="&Show Birthdays", en="Show birthdays", fr="Afficher les anniversaires",
  es="Mostrar cumpleaños")
E("menu.backup_create", old="&Create Backup ...", en="Create backup…", fr="Créer une sauvegarde…",
  es="Crear copia de seguridad…")
E("menu.backup_restore", old="&Replay Backup...", en="Restore backup…",
  fr="Restaurer une sauvegarde…", es="Restaurar copia de seguridad…")
E("menu.import_csv", old="Import (CVS) &Address Book ...", en="Import address book (CSV)…",
  fr="Importer un carnet d’adresses (CSV)…", es="Importar libreta de direcciones (CSV)…")
E("menu.schedule_doc", old="&Timetable Document ...", en="Schedule document…",
  fr="Document de l’emploi du temps…", es="Documento de horario…")
E("menu.recital_candidates", old="&Concert Candidates ...", en="Recital candidates…",
  fr="Candidats aux auditions…", es="Candidatos a audición…")
E("menu.ensemble_candidates", old="&Ensemble Candidates ...", en="Ensemble candidates…",
  fr="Candidats aux ensembles…", es="Candidatos a conjunto…")
E("menu.dayview", old="&Daily Schedule ...", en="Daily overview…", fr="Aperçu du jour…",
  es="Resumen del día…")

# ---------------------------------------------------------------- navigation
E("nav.schedule", old="Timetable", en="Schedule", fr="Emploi du temps", es="Horario",
  c="Weekly lesson schedule (timetable).")
E("nav.student_list", old="Pupil List", en="Student list", fr="Liste des élèves", es="Lista de alumnos")
E("nav.student_archive", old="Pupil Archive", en="Student archive", fr="Archives des élèves",
  es="Archivo de alumnos")
E("nav.today", en="Today", de="Heute", fr="Aujourd’hui", es="Hoy")
E("nav.students", en="Students", de="Schüler", fr="Élèves", es="Alumnos")
E("nav.more", en="More", de="Mehr", fr="Plus", es="Más", c="Tab that lists all further tools.")
E("nav.candidates", en="Candidates", de="Kandidaten", fr="Candidats", es="Candidatos",
  c="Short label for recital and ensemble candidates.")
E("nav.events", en="Events", de="Veranstaltungen", fr="Événements", es="Eventos",
  c="Tab with recitals, concerts and other events.")
E("app.under_construction", en="This area is being built for Qupil 2.",
  de="Dieser Bereich entsteht gerade für Qupil 2.",
  fr="Cette partie de Qupil 2 est en cours de développement.",
  es="Esta sección de Qupil 2 está en desarrollo.",
  c="Placeholder on pages of the rewrite that are not finished yet.")

# ---------------------------------------------------------------- today (new)
E("today.notices", en="Notices", de="Hinweise", fr="À noter", es="Avisos")
E("notice.birthday_today", en="Birthday today: %1 turns %2", de="Heute Geburtstag: %1 wird %2",
  fr="Anniversaire aujourd’hui : %1 fête ses %2 ans", es="Cumpleaños hoy: %1 cumple %2")
E("notice.birthday_one", en="Birthday: %1 (%2, %3)", de="Geburtstag: %1 (%2, %3)",
  fr="Anniversaire : %1 (%2, %3 ans)", es="Cumpleaños: %1 (%2, %3)")
E("notice.birthday_several", en="Had birthdays: %1", de="Hatten Geburtstag: %1",
  fr="Ont eu leur anniversaire : %1", es="Cumplieron años: %1")
E("notice.more", src="+ %n more notice(s)", en=["+ %n more notice", "+ %n more notices"],
  de=["+ %n weiterer Hinweis", "+ %n weitere Hinweise"], fr=["+ %n autre avis", "+ %n autres avis"],
  es=["+ %n aviso más", "+ %n avisos más"])
E("today.later", en="Later today", de="Später heute", fr="Plus tard aujourd’hui", es="Más tarde hoy")
E("today.remaining", src="%n min left",
  en=["%n min left", "%n min left"], de=["noch %n Min.", "noch %n Min."],
  fr=["encore %n min", "encore %n min"], es=["queda %n min", "quedan %n min"],
  c="Remaining time of the running lesson.")
E("today.show_irregular", en="Show irregular lessons (%1)", de="Unregelmäßige Termine (%1) anzeigen",
  fr="Afficher les cours irréguliers (%1)", es="Mostrar clases irregulares (%1)",
  c="%1 = number of lessons")
E("today.birthday", en="Birthday today", de="Geburtstag heute", fr="Anniversaire aujourd’hui",
  es="Cumpleaños hoy")
E("today.birthday_turns", en="%1 turns %2", de="%1 wird %2", fr="%1 fête ses %2 ans",
  es="%1 cumple %2", c="%1 = student name, %2 = new age")
E("today.reminder_at", en="Reminder · %1", de="Erinnerung · %1", fr="Rappel · %1",
  es="Recordatorio · %1", c="%1 = time")
E("today.overdue", src="%n student(s) overdue",
  en=["%n student overdue", "%n students overdue"], de=["%n Schüler überfällig", "%n Schüler überfällig"],
  fr=["%n élève en retard", "%n élèves en retard"], es=["%n alumno pendiente", "%n alumnos pendientes"],
  c="Number of overdue recital candidates.")
E("today.no_lessons", en="No lessons today", de="Heute kein Unterricht", fr="Pas de cours aujourd’hui",
  es="Hoy no hay clases")

# ---------------------------------------------------------------- general actions (new)
E("common.new_item", en="New", de="Neu", fr="Nouveau", es="Nuevo", c="Button that creates a student or lesson.")
E("common.more_actions", en="More actions", de="Weitere Aktionen", fr="Plus d’actions", es="Más acciones")
E("common.done", en="Done", de="Fertig", fr="Terminé", es="Listo")
E("common.back", en="Back", de="Zurück", fr="Retour", es="Atrás")
E("common.close", en="Close", de="Schließen", fr="Fermer", es="Cerrar")
E("common.show_more", en="Show more", de="Mehr anzeigen", fr="Afficher plus", es="Mostrar más",
  c="Below a long note or plan that is shown shortened")
E("common.show_less", en="Show less", de="Weniger anzeigen", fr="Afficher moins", es="Mostrar menos",
  c="Below a long note or plan that is unfolded")
E("common.share", en="Share", de="Teilen", fr="Partager", es="Compartir")
E("common.undo", en="Undo", de="Rückgängig", fr="Annuler", es="Deshacer")
E("common.search", en="Search", de="Suchen", fr="Rechercher", es="Buscar")

# ---------------------------------------------------------------- schedule
E("schedule.stats", old="Lessons: %1 - Pupils: %2 ", en="Lessons: %1 – Students: %2",
  fr="Cours : %1 – Élèves : %2", es="Clases: %1 – Alumnos: %2", c="%1, %2 = numbers")
E("schedule.irregular_dates", old="irregular dates", en="Irregular dates", fr="Dates irrégulières",
  es="Fechas irregulares")
E("schedule.as_of", old="Status: ", en="As of:", fr="État au :", es="A fecha de:",
  c="Precedes the date a document was created.")

# ---------------------------------------------------------------- lessons
E("lesson.tab.details", old="Details", en="Details", fr="Détails", es="Detalles")
E("lesson.label.type", old="Lesson Type:", en="Lesson type:", fr="Type de cours :", es="Tipo de clase:")
E("lesson.type.individual", old="Individual Lesson", en="Individual lesson", fr="Cours individuel",
  es="Clase individual")
E("lesson.type.group", old="Group Lesson", en="Group lesson", fr="Cours collectif", es="Clase grupal")
E("lesson.type.ensemble", old="Ensemble Lesson", en="Ensemble lesson", fr="Cours d’ensemble",
  es="Clase de conjunto")
E("lesson.name.heading", old="Lesson Description", en="Lesson name", fr="Nom du cours",
  es="Nombre de la clase")
E("lesson.name.auto", old="Create Automatically:", en="Generate automatically:",
  fr="Générer automatiquement :", es="Generar automáticamente:")
E("lesson.name.manual", old="Manually:", en="Manually:", fr="Manuellement :", es="Manualmente:")
E("lesson.label.time", old="Lesson Time:", en="Lesson time:", fr="Horaire du cours :",
  es="Horario de la clase:")
E("lesson.time.fixed", old="Fixed Time:", en="Fixed time:", fr="Horaire fixe :", es="Horario fijo:")
E("lesson.time.irregular", old="Irregular Lesson", en="Irregular lesson", fr="Cours irrégulier",
  es="Clase irregular")
E("lesson.label.location", old="Location:", pick="Unterrichtsort:", en="Location:",
  fr="Lieu du cours :", es="Lugar de la clase:")
E("lesson.label.students", old="Pupils:", en="Students:", fr="Élèves :", es="Alumnos:")
E("lesson.label.students_in", old="Pupils in Lesson:", en="Students in this lesson:",
  fr="Élèves du cours :", es="Alumnos de la clase:")
E("lesson.label.available", old="Available Pupils:", en="Available students:",
  fr="Élèves disponibles :", es="Alumnos disponibles:")
E("lesson.delete", old="Delete &Lesson", en="Delete lesson", fr="Supprimer le cours",
  es="Eliminar clase", merged=["Delete Lesson", "Delete Lesson - Qupil"])
E("lesson.delete.confirm", old="Do you really want to delete the selected lesson?",
  en="Do you really want to delete the selected lesson?",
  fr="Voulez-vous vraiment supprimer le cours sélectionné ?",
  es="¿Seguro que desea eliminar la clase seleccionada?")
E("lesson.time_changed",
  en="The day or time of this lesson was changed on another device meanwhile. The new one is shown here now. Please check it and save again.",
  de="Tag oder Uhrzeit dieses Unterrichts wurden inzwischen auf einem anderen Gerät geändert. Hier steht jetzt der neue Termin. Bitte prüfen und noch einmal speichern.",
  fr="Le jour ou l’heure de ce cours ont été modifiés entre-temps sur un autre appareil. Le nouvel horaire est maintenant affiché ici. Veuillez le vérifier et enregistrer de nouveau.",
  es="El día o la hora de esta clase se han cambiado mientras tanto en otro dispositivo. Aquí se muestra ahora el nuevo horario. Compruébelo y guarde de nuevo.",
  c="Message in the lesson window; nothing was saved yet")
E("event.time_changed",
  en="The day or time was changed on another device meanwhile. The new one is shown here now. Please check it and save again.",
  de="Tag oder Uhrzeit wurden inzwischen auf einem anderen Gerät geändert. Hier steht jetzt der neue Termin. Bitte prüfen und noch einmal speichern.",
  fr="Le jour ou l’heure ont été modifiés entre-temps sur un autre appareil. Le nouvel horaire est maintenant affiché ici. Veuillez le vérifier et enregistrer de nouveau.",
  es="El día o la hora se han cambiado mientras tanto en otro dispositivo. Aquí se muestra ahora el nuevo horario. Compruébelo y guarde de nuevo.",
  c="Message in the window of an event or an activity; nothing was saved yet")
E("reminder.changed_elsewhere",
  en="When this reminder comes was changed on another device meanwhile. The new choice is shown here now. Please check it and save again.",
  de="Wann diese Erinnerung kommt, wurde inzwischen auf einem anderen Gerät geändert. Hier steht jetzt die neue Auswahl. Bitte prüfen und noch einmal speichern.",
  fr="Le moment de ce rappel a été modifié entre-temps sur un autre appareil. Le nouveau choix est maintenant affiché ici. Veuillez le vérifier et enregistrer de nouveau.",
  es="El momento de este recordatorio se ha cambiado mientras tanto en otro dispositivo. Aquí se muestra ahora la nueva elección. Compruébela y guarde de nuevo.",
  c="Message in the reminder window; nothing was saved yet")
E("lesson.individual_one_student",
  old="You can not assign more than one student to an individual lesson \nPlease change the number of students to save!",
  en="An individual lesson can only have one student. Please change the number of students to save.",
  fr="Un cours individuel ne peut compter qu’un seul élève. Veuillez modifier le nombre d’élèves pour enregistrer.",
  es="Una clase individual solo puede tener un alumno. Cambie el número de alumnos para guardar.")
E("lesson.prefix.individual", old="IL-", en="IL-", fr="CI-", es="CI-",
  c="Abbreviation at the start of automatically generated names of individual lessons.")
E("lesson.prefix.group", old="GL-", en="GL-", fr="CC-", es="CG-",
  c="Abbreviation at the start of automatically generated names of group lessons.")
E("lesson.prefix.ensemble", old="EnsL-", en="EnsL-", fr="CE-", es="CC-",
  c="Abbreviation at the start of automatically generated names of ensemble lessons.")
E("lesson.new_name", code="EU - neu", de="EU - neu", en="IL – new", fr="CI – nouveau",
  es="CI – nueva", c="Name of a newly created lesson before it is configured.",
  note="In 1.4.1 hartkodiert (mainwindowimpl.cpp)")
E("lesson.inactive_suffix", old="(inactive)", en="(inactive)", fr="(inactif)", es="(inactiva)",
  c="Appended to the name of a lesson the student no longer attends.")
E("lesson.choose", en="Choose lesson", de="Unterricht wählen", fr="Choisir le cours", es="Elegir clase")
E("lesson.pick_students", en="Choose students", de="Schüler auswählen", fr="Choisir les élèves", es="Elegir alumnos")
E("lesson.pick_student", en="Choose student", de="Schüler auswählen", fr="Choisir l’élève", es="Elegir alumno")
E("lesson.pick_other_student", en="Choose another student", de="Anderen Schüler auswählen",
  fr="Choisir un autre élève", es="Elegir otro alumno")

# ---------------------------------------------------------------- students
E("student.new.first_name", old="New", en="New", fr="Nouvel", es="Nuevo",
  c="First name of a newly created student; the last name is the word 'Student' (common.student), giving e.g. 'New Student'.")
E("student.delete", old="Delete &Pupil", en="Delete student", fr="Supprimer l’élève",
  es="Eliminar alumno", merged=["Delete Pupil"])
E("student.delete.confirm", old="Do you really want to delete the pupil \"%1\" ?",
  en="Do you really want to delete the student “%1”?",
  fr="Voulez-vous vraiment supprimer l’élève « %1 » ?",
  es="¿Seguro que desea eliminar al alumno “%1”?", c="%1 = student name")
E("student.archive", old="&Archive Pupil", en="Archive student", fr="Archiver l’élève",
  es="Archivar alumno", merged=["Archive Pupil"])
E("student.archive_delete", old="Archive and &Delete Pupil", en="Archive and delete student",
  fr="Archiver et supprimer l’élève", es="Archivar y eliminar alumno",
  merged=["Archive and Delete Pupil"])
E("student.tab.personal", old="&Personal Data", en="Personal data", fr="Données personnelles",
  es="Datos personales", merged=["Personal data"])
E("student.tab.loans", old="&Loaned Music", en="Borrowed sheet music", fr="Partitions empruntées",
  es="Partituras prestadas")
E("student.tab.data_short", en="Data", de="Daten", fr="Données", es="Datos",
  c="Short tab label for personal data on phones.")
E("student.tab.loans_short", en="Loans", de="Leihnoten", fr="Prêts", es="Préstamos",
  c="Short tab label for borrowed sheet music on phones.")
E("student.search", en="Search students", de="Schüler suchen", fr="Rechercher des élèves",
  es="Buscar alumnos")
E("student.label.age", old="Age:", en="Age:", fr="Âge :", es="Edad:")
E("student.label.parents", old="Parents:", en="Parents:", fr="Parents :", es="Padres:")
E("student.mother_name", old="Name (Mother)", en="Mother’s name", fr="Nom de la mère",
  es="Nombre de la madre", merged=["Name (Mother):"])
E("student.mother_phone", old="Phone (Mother)", en="Mother’s phone", fr="Téléphone de la mère",
  es="Teléfono de la madre", merged=["Phone (Mother):"])
E("student.mother_note", en="Note on the mother", de="Notiz (Mutter)", fr="Remarque sur la mère",
  es="Nota sobre la madre", c="Free note about the student's mother (e.g. when she can be reached).")
E("student.father_name", old="Name (Father)", en="Father’s name", fr="Nom du père",
  es="Nombre del padre", merged=["Name (Father):"])
E("student.father_phone", old="Phone (Father)", en="Father’s phone", fr="Téléphone du père",
  es="Teléfono del padre", merged=["Phone (Father):"])
E("student.father_note", en="Note on the father", de="Notiz (Vater)", fr="Remarque sur le père",
  es="Nota sobre el padre", c="Free note about the student's father (e.g. when he can be reached).")
E("student.lesson_since", old="Lesson since", en="Lessons since", fr="Cours depuis", es="Clases desde", merged=["Lesson since:"])
E("student.label.total", old="Total:", en="Total:", fr="Total :", es="Total:",
  c="Followed by the total number of years of lessons.")
E("student.label.recital_interval", old="Personal Concert Interval:",
  en="Personal recital interval:", fr="Intervalle personnel entre auditions :",
  es="Intervalo personal entre audiciones:")
E("student.ensemble_expected", old="Participation in Ensemble Expected",
  en="Ensemble participation expected", fr="Participation à un ensemble attendue",
  es="Se espera participación en un conjunto")
E("student.label.inventory_number", old="Inventory Number:", en="Inventory number:",
  fr="Numéro d’inventaire :", es="Número de inventario:")
E("student.rented_since", old="Rented since", en="Rented since", fr="Loué depuis le",
  es="Alquilado desde", merged=["Rented since:"])
E("student.rental_description", old="Rental instrument description",
  en="Rental instrument description", fr="Désignation de l’instrument en location",
  es="Descripción del instrumento de alquiler")

# ---------------------------------------------------------------- archive
E("archive.entry", old="Archive Entry", en="Archive entry", fr="Fiche d’archive", es="Ficha archivada")
E("archive.delete_entry", old="Delete Archive Entry", en="Delete archive entry",
  fr="Supprimer la fiche d’archive", es="Eliminar ficha archivada",
  merged=["&Delete Archive Entry"])
E("archive.delete.confirm", old="Do you really want to delete the archive entry \"%1\" ?",
  en="Do you really want to delete the archive entry “%1”?",
  fr="Voulez-vous vraiment supprimer la fiche d’archive « %1 » ?",
  es="¿Seguro que desea eliminar la ficha archivada “%1”?", c="%1 = name of the entry")
E("archive.doc.notes_and_pieces", old="Lesson notes and music pieces", en="Lesson notes and pieces",
  fr="Notes de cours et morceaux", es="Notas de clase y obras")
E("archive.doc.lessons_taken", old="The student took part in the following lessons",
  en="The student attended the following lessons", fr="L’élève a suivi les cours suivants",
  es="El alumno ha asistido a las siguientes clases")
E("archive.doc.activities", old="Activities of the student", en="Student’s activities",
  fr="Activités de l’élève", es="Actividades del alumno")

# ---------------------------------------------------------------- notes
E("note.add", old="&Add new note", en="Add new note", fr="Ajouter une note", es="Añadir nota")
E("note.delete", old="&Delete note", en="Delete note", fr="Supprimer la note", es="Eliminar nota")
E("note.copied_from",
  en="New note with the text of %1. The old note stays as it is.",
  de="Neue Notiz mit dem Text vom %1. Die alte Notiz bleibt, wie sie ist.",
  fr="Nouvelle note avec le texte du %1. L’ancienne note reste telle quelle.",
  es="Nueva nota con el texto del %1. La nota anterior queda como está.",
  c="Note editor, after 'New note from this' in an older note's menu; %1 = date of that note")
E("note.copied_short", en="Text of %1 taken over", de="Text vom %1 übernommen", fr="Texte du %1 repris",
  es="Texto del %1 copiado", c="Note editor on phones, after 'New note from this'; %1 = its date")
E("note.draft_restored", en="Not saved yet – draft of %1, %2", de="Noch nicht gespeichert – Entwurf vom %1, %2",
  fr="Pas encore enregistré – brouillon du %1, %2", es="Aún no guardado – borrador del %1, %2",
  c="Note editor opened again at the start with text that was not saved when Qupil was closed; %1 = date, %2 = time")
E("note.clear", en="Clear", de="Leeren", fr="Vider", es="Vaciar", c="Empties the note editor")
E("note.delete.confirm", en="The note of %1 will be deleted.", de="Die Notiz vom %1 wird gelöscht.",
  fr="La note du %1 sera supprimée.", es="Se eliminará la nota del %1.", c="%1 = date of the note")
E("note.delete.for_all", src="Delete for all %n students of the group",
  en=["Delete for %n student", "Delete for all %n students of the group"],
  de=["Für %n Schüler löschen", "Für alle %n Schüler der Gruppe löschen"],
  fr=["Supprimer pour %n élève", "Supprimer pour les %n élèves du groupe"],
  es=["Eliminar para %n alumno", "Eliminar para los %n alumnos del grupo"],
  c="Check box when deleting a note of a group lesson.")
E("plan.label", en="Plan", de="Planung", fr="Préparation", es="Planificación",
  c="Lesson plan: what the teacher plans before a lesson (button, field label)")
E("plan.for_all", en="Plan for everybody", de="Planung für alle", fr="Préparation pour tous",
  es="Planificación para todos", c="Button in a group's or ensemble's lesson view, next to lesson.note_for_all")
E("plan.new", en="New plan", de="Neue Planung", fr="Nouvelle préparation", es="Nueva planificación")
E("plan.edit", en="Change plan", de="Planung ändern", fr="Modifier la préparation", es="Cambiar planificación")
E("plan.save", en="Save plan", de="Planung speichern", fr="Enregistrer la préparation", es="Guardar planificación")
E("plan.for_lesson", en="For the lesson on", de="Für die Stunde am", fr="Pour le cours du", es="Para la clase del",
  c="Label above the date of a plan")
E("plan.placeholder", en="What do you plan for the lesson? One point per line; after an empty line a block with a heading begins.",
  de="Was nehmen Sie sich für die Stunde vor? Ein Punkt pro Zeile; nach einer Leerzeile beginnt ein Block mit Überschrift.",
  fr="Que prévoyez-vous pour le cours ? Un point par ligne ; après une ligne vide commence un bloc avec un titre.",
  es="¿Qué planea para la clase? Un punto por línea; tras una línea vacía empieza un bloque con título.",
  c="Placeholder of the plan field, may take several lines")
E("plan.hint.lines", en="Each line is a point; after an empty line a block begins, its first line is the heading.",
  de="Jede Zeile ist ein Punkt; nach einer Leerzeile beginnt ein Block, seine erste Zeile ist die Überschrift.",
  fr="Chaque ligne est un point ; après une ligne vide commence un bloc, sa première ligne en est le titre.",
  es="Cada línea es un punto; tras una línea vacía empieza un bloque, su primera línea es el título.",
  c="Below the plan field once it has text (the empty field says the same)")
E("plan.hint", en="A plan is not a note yet: after the lesson you turn it into the note, and what was not covered stays planned for the next lesson.",
  de="Die Planung ist noch keine Notiz: Nach der Stunde machen Sie daraus die Notiz, was nicht dran war, bleibt für die nächste Stunde.",
  fr="La préparation n’est pas encore une note : après le cours, vous en faites la note, et ce qui n’a pas été fait reste prévu pour le cours suivant.",
  es="La planificación aún no es una nota: después de la clase la convierte en nota, y lo que no se trabajó queda planificado para la próxima clase.")
E("plan.title_for", en="Plan for %1", de="Planung für %1", fr="Préparation pour %1", es="Planificación para %1",
  c="%1 = plan.today_at or a date with weekday")
E("plan.today_at", en="today, %1", de="heute, %1", fr="aujourd’hui, %1", es="hoy, %1", c="%1 = time of the lesson")
E("plan.lesson_over", en="What did you cover? That becomes the note of this lesson.",
  de="Was davon war dran? Daraus wird die Notiz zur Stunde.",
  fr="Qu'avez-vous travaillé ? Cela devient la note du cours.",
  es="¿Qué se trabajó? Eso pasa a ser la nota de la clase.",
  c="Plan card once the lesson has begun (also while it is still running)")
E("plan.more_points", src="+ %n more point(s)",
  en=["+ %n more point", "+ %n more points"],
  de=["+ %n weiterer Punkt", "+ %n weitere Punkte"],
  fr=["+ %n autre point", "+ %n autres points"],
  es=["+ %n punto más", "+ %n puntos más"],
  c="Running lesson: a long plan shows its first 4 points, then this")
E("plan.make_note", en="Turn into a note", de="Notiz daraus machen", fr="En faire une note", es="Convertir en nota")
E("plan.make_tasks", en="Turn into tasks", de="Aufgaben daraus machen", fr="En faire des devoirs",
  es="Convertir en tareas", c="Plan of a student coupled with the practice book")
E("plan.lesson_over_tasks", en="What did you cover? That becomes the tasks of this lesson.",
  de="Was davon war dran? Daraus werden die Aufgaben der Stunde.",
  fr="Qu'avez-vous travaillé ? Cela devient les devoirs du cours.",
  es="¿Qué se trabajó? Eso pasa a ser las tareas de la clase.")
E("plan.finish.tasks_info", en="What is ticked becomes the tasks of %1.", de="Was angehakt ist, wird zu Aufgaben vom %1.",
  fr="Ce qui est coché devient les devoirs du %1.", es="Lo marcado pasa a ser las tareas del %1.")
E("plan.finish.private_info", en="With the lock: into your private note instead.",
  de="Mit Schloss: stattdessen in Ihre private Notiz.", fr="Avec le cadenas : dans votre note privée à la place.",
  es="Con el candado: a su nota privada en su lugar.")
E("plan.finish.tasks", en="Save as tasks", de="Als Aufgaben speichern", fr="Enregistrer comme devoirs",
  es="Guardar como tareas")
E("plan.postpone", en="Move to the next lesson", de="Auf nächste Stunde schieben", fr="Reporter au cours suivant",
  es="Pasar a la próxima clase")
E("plan.postponed", en="Moved to %1", de="Verschoben auf %1", fr="Reporté au %1", es="Pasado al %1", c="%1 = date")
E("plan.discard", en="Discard plan", de="Planung verwerfen", fr="Supprimer la préparation", es="Descartar planificación")
E("plan.discard.confirm", en="The plan for %1 will be deleted.", de="Die Planung für %1 wird gelöscht.",
  fr="La préparation pour %1 sera supprimée.", es="Se eliminará la planificación para %1.", c="%1 = date")
E("plan.finish.title", en="What did you cover?", de="Was war dran?", fr="Qu’avez-vous fait ?", es="¿Qué se trabajó?",
  c="Title: the points of a plan to tick after the lesson")
E("plan.finish.info", en="The ticked points become the note of %1 – what was not covered stays planned for the next lesson (%2).",
  de="Die angehakten Punkte werden zur Notiz vom %1 – was nicht dran war, bleibt als Planung für die nächste Stunde (%2).",
  fr="Les points cochés deviennent la note du %1 – ce qui n’a pas été fait reste prévu pour le cours suivant (%2).",
  es="Los puntos marcados se convierten en la nota del %1; lo que no se trabajó queda planificado para la próxima clase (%2).",
  c="%1 = date of the lesson, %2 = date of the next lesson")
E("plan.finish.blocks", en="What is ticked becomes the note of %1.", de="Was angehakt ist, wird zur Notiz vom %1.",
  fr="Ce qui est coché devient la note du %1.", es="Lo marcado se convierte en la nota del %1.",
  c="%1 = date of the lesson; plan.finish.blocks_left may follow")
E("plan.finish.blocks_left", en="Still planned for the next lesson (%2): %1.",
  de="Weiter geplant für die nächste Stunde (%2): %1.",
  fr="Reste prévu pour le cours suivant (%2) : %1.",
  es="Sigue planificado para la próxima clase (%2): %1.",
  c="%1 = headings of the blocks not or not completely ticked (block.quoted, block.lines_of, block.and), %2 = date of the next lesson")
E("plan.from_note", en="Plan for the next lesson", de="Für die nächste Stunde planen", fr="Prévoir pour le cours suivant",
  es="Planificar para la próxima clase", c="Button next to edit and delete of a note")
E("plan.from_note.title", en="Plan the next lesson", de="Nächste Stunde planen", fr="Préparer le cours suivant",
  es="Planificar la próxima clase")
E("plan.from_note.save", en="Plan", de="Planen", fr="Prévoir", es="Planificar")
E("plan.from_note.source", en="From the note of %1", de="Aus der Notiz vom %1", fr="De la note du %1", es="De la nota del %1",
  c="%1 = date with weekday")
E("plan.from_note.none", en="Tick what should come up again in the next lesson.",
  de="Haken Sie an, was in der nächsten Stunde noch einmal dran sein soll.",
  fr="Cochez ce qui doit revenir au cours suivant.", es="Marque lo que debe volver a trabajarse en la próxima clase.")
E("plan.from_note.add", en="Added to the plan for %2: %1. The note stays as it is.",
  de="Neu in der Planung für %2: %1. Die Notiz bleibt, wie sie ist.",
  fr="Ajouté à la préparation du %2 : %1. La note reste telle quelle.",
  es="Se añade a la planificación del %2: %1. La nota queda como está.",
  c="%1 = headings of the ticked blocks, %2 = date of the next lesson, which has a plan already")
E("plan.from_note.new", en="Plan for %2: %1. The note stays as it is.",
  de="Planung für %2: %1. Die Notiz bleibt, wie sie ist.",
  fr="Préparation du %2 : %1. La note reste telle quelle.",
  es="Planificación del %2: %1. La nota queda como está.",
  c="%1 = headings of the ticked blocks, %2 = date of the next lesson")
E("plan.from_note.done", en="Planned for %1", de="Geplant für %1", fr="Prévu pour le %1", es="Planificado para el %1",
  c="Toast, %1 = date with weekday")
E("block.quoted", en="“%1”", de="„%1“", fr="« %1 »", es="«%1»", c="The heading of a block in a sentence")
E("block.lines_of", en="%1 (%2 of %3 lines)", de="%1 (%2 von %3 Zeilen)", fr="%1 (%2 lignes sur %3)",
  es="%1 (%2 de %3 líneas)", c="%1 = quoted heading of a block, %2 = how many of its %3 lines")
E("block.and", en="%1 and %2", de="%1 und %2", fr="%1 et %2", es="%1 y %2",
  c="%1 = several quoted headings with commas, %2 = the last one")
E("block.more_lines", src="%n more line(s)",
  en=["%n more line", "%n more lines"], de=["noch %n Zeile", "noch %n Zeilen"],
  fr=["encore %n ligne", "encore %n lignes"], es=["%n línea más", "%n líneas más"],
  c="Screen readers: a block of a note or plan, its heading comes first")
E("plan.finish.none", en="Nothing ticked: to keep the whole plan, choose “Move to the next lesson” under “…”.",
  de="Nichts angehakt: Um die ganze Planung zu behalten, wählen Sie unter „…“ „Auf nächste Stunde schieben“.",
  fr="Rien de coché : pour garder toute la préparation, choisissez « Reporter au cours suivant » sous « … ».",
  es="Nada marcado: para conservar toda la planificación, elija «Pasar a la próxima clase» en «…».")
E("plan.finish.save", en="Save as note", de="Als Notiz speichern", fr="Enregistrer comme note", es="Guardar como nota")
E("plan.finish.edit", en="Edit before saving", de="Vor dem Speichern noch bearbeiten", fr="Modifier avant d’enregistrer",
  es="Editar antes de guardar")
E("plan.from", src="From the plan of %1 · %n point(s) stay(s) planned for the next lesson.",
  en=["From the plan of %1 · %n point stays planned for the next lesson.",
      "From the plan of %1 · %n points stay planned for the next lesson."],
  de=["Aus der Planung vom %1 · %n Punkt bleibt für die nächste Stunde geplant.",
      "Aus der Planung vom %1 · %n Punkte bleiben für die nächste Stunde geplant."],
  fr=["De la préparation du %1 · %n point reste prévu pour le cours suivant.",
      "De la préparation du %1 · %n points restent prévus pour le cours suivant."],
  es=["De la planificación del %1 · %n punto queda planificado para la próxima clase.",
      "De la planificación del %1 · %n puntos quedan planificados para la próxima clase."],
  c="%1 = date of the lesson; above a note made from a plan")
E("plan.from_all", en="From the plan of %1.", de="Aus der Planung vom %1.", fr="De la préparation du %1.",
  es="De la planificación del %1.", c="%1 = date of the lesson; above a note made from a whole plan")
E("plan.planned_today", en="Planned for today", de="Geplant für heute", fr="Prévu pour aujourd’hui",
  es="Planificado para hoy")
E("plan.planned", en="Planned", de="Geplant", fr="Prévu", es="Planificado",
  c="Symbol on a lesson or student with a plan (for screen readers), and before the first point")
E("plan.planned_for", en="Planned for %1", de="Geplant für %1", fr="Prévu pour le %1", es="Planificado para el %1",
  c="Before the points of a plan for a coming lesson (not today's); %1 = weekday and date")
E("note.new", en="New note", de="Neue Notiz", fr="Nouvelle note", es="Nueva nota")
E("note.save", en="Save note", de="Notiz speichern", fr="Enregistrer la note", es="Guardar nota")
# ---- practice book: coupling (BookletSheet)
E("booklet.title", en="Qupil Practice", de="Qupil Üben", fr="Qupil Practice", es="Qupil Practice",
  c="Name of the student app under its icon (brand name; French and Spanish use the English one)")
E("booklet.menu", en="Couple with Qupil Practice …", de="Mit Qupil Üben koppeln …", fr="Relier à Qupil Practice …",
  es="Vincular con Qupil Practice …",
  c="Student menu: couple the student with the practice book app")
E("booklet.menu_coupled", en="Qupil Practice (coupled) …", de="Qupil Üben (gekoppelt) …",
  fr="Qupil Practice (relié) …", es="Qupil Practice (vinculado) …")
E("booklet.intro",
  en="With the Qupil Practice app %1 sees the tasks of the lessons on their own phone and can say how practising went. "
     "The data stays in your Nextcloud, end-to-end encrypted.",
  de="Mit der App Qupil Üben sieht %1 die Aufgaben aus dem Unterricht auf dem eigenen Handy und kann sagen, wie das Üben lief. "
     "Die Daten bleiben in Ihrer Nextcloud, Ende-zu-Ende verschlüsselt.",
  fr="Avec l’application Qupil Practice, %1 voit les devoirs des cours sur son téléphone et peut dire comment s’est passé le travail. "
     "Les données restent dans votre Nextcloud, chiffrées de bout en bout.",
  es="Con la aplicación Qupil Practice, %1 ve las tareas de las clases en su móvil y puede contar cómo fue la práctica. "
     "Los datos quedan en su Nextcloud, cifrados de extremo a extremo.")
E("booklet.coupled_text",
  en="%1 scans this code with the phone's camera. Tasks you give from now on show in the app.",
  de="%1 scannt diesen Code mit der Kamera des Handys. Aufgaben, die Sie ab jetzt geben, erscheinen in der App.",
  fr="%1 scanne ce code avec l’appareil photo du téléphone. Les devoirs donnés désormais apparaissent dans l’application.",
  es="%1 escanea este código con la cámara del móvil. Las tareas que dé a partir de ahora aparecen en la aplicación.")
E("booklet.teacher_name", en="Your name in Qupil Practice", de="Ihr Name in Qupil Üben",
  fr="Votre nom dans Qupil Practice", es="Su nombre en Qupil Practice")
E("booklet.teacher_name_placeholder", en="e.g. Ms Rau", de="z. B. Frau Rau", fr="p. ex. Mme Rau", es="p. ej. Sra. Rau")
E("booklet.needs_nextcloud", en="Qupil Practice uses the Nextcloud of the sync. Connect it under More › Settings › Sync first.",
  de="Qupil Üben nutzt die Nextcloud der Synchronisierung. Verbinden Sie sie zuerst unter Mehr › Einstellungen › Synchronisation.",
  fr="Qupil Practice utilise le Nextcloud de la synchronisation. Connectez-le d’abord sous Plus › Paramètres › Synchronisation.",
  es="Qupil Practice usa el Nextcloud de la sincronización. Conéctelo primero en Más › Ajustes › Sincronización.")
E("booklet.couple", en="Couple", de="Koppeln", fr="Relier", es="Vincular")
E("booklet.coupling", en="Coupling …", de="Wird gekoppelt …", fr="Liaison …", es="Vinculando …")
E("booklet.qr", en="QR code for Qupil Practice", de="QR-Code für Qupil Üben",
  fr="Code QR pour Qupil Practice", es="Código QR para Qupil Practice")
E("booklet.qr_hint", en="The code is the key: show it only to this student (or their parents).",
  de="Der Code ist der Schlüssel: Zeigen Sie ihn nur diesem Schüler bzw. den Eltern.",
  fr="Le code est la clé : ne le montrez qu’à cet élève (ou à ses parents).",
  es="El código es la llave: muéstrelo solo a este alumno (o a sus padres).")
E("booklet.send_link", en="Send the link instead", de="Stattdessen Link schicken", fr="Envoyer le lien à la place",
  es="Enviar el enlace en su lugar")
E("booklet.link_message", en="%1, here is your link for Qupil Practice: open it on your phone (with the app installed).",
  de="%1, hier ist dein Link für Qupil Üben: Öffne ihn auf deinem Handy (mit installierter App).",
  fr="%1, voici ton lien pour Qupil Practice : ouvre-le sur ton téléphone (avec l’application installée).",
  es="%1, aquí tienes tu enlace para Qupil Practice: ábrelo en tu móvil (con la aplicación instalada).",
  c="Message with the coupling link to the student (the student app says du)")
E("booklet.copy_link", en="Copy the coupling link to the clipboard", de="Kopplungslink in Zwischenablage kopieren",
  fr="Copier le lien dans le presse-papiers", es="Copiar el enlace al portapapeles",
  c="Desktop, instead of “Send the link instead”: there is no share menu, the link goes to the clipboard")
E("booklet.link_copied_desktop", en="Coupling link copied", de="Kopplungslink kopiert", fr="Lien copié",
  es="Enlace copiado")
E("task.question_from", en="Question from %1", de="Frage vom %1", fr="Question du %1", es="Pregunta del %1",
  c="A question the student sent from the students' app; %1 is the date")
E("task.questions_read", en="Read", de="Gelesen", fr="Lu", es="Leído",
  c="Button: the student's questions are read (past participle), they leave the lesson's card")
E("booklet.link_copied", en="Link copied – paste it into a message", de="Link kopiert – zum Einfügen in eine Nachricht",
  fr="Lien copié – à coller dans un message", es="Enlace copiado: péguelo en un mensaje")
E("booklet.read_only", en="Your Nextcloud does not allow uploads by link: the student sees the tasks but cannot send anything back.",
  de="Ihre Nextcloud erlaubt kein Hochladen per Link: Der Schüler sieht die Aufgaben, kann aber nichts zurückschicken.",
  fr="Votre Nextcloud n’autorise pas l’envoi par lien : l’élève voit les devoirs mais ne peut rien renvoyer.",
  es="Su Nextcloud no permite subir por enlace: el alumno ve las tareas pero no puede enviar nada.")
E("booklet.devices.none", en="No device connected yet.", de="Noch kein Gerät verbunden.",
  fr="Aucun appareil connecté pour l’instant.", es="Aún no hay ningún dispositivo conectado.")
E("booklet.devices.one", en="1 device connected", de="1 Gerät verbunden", fr="1 appareil connecté",
  es="1 dispositivo conectado")
E("booklet.devices.one_since", en="1 device connected (since %1)", de="1 Gerät verbunden (seit %1)",
  fr="1 appareil connecté (depuis le %1)", es="1 dispositivo conectado (desde el %1)")
E("booklet.devices.many", en="%1 devices connected", de="%1 Geräte verbunden", fr="%1 appareils connectés",
  es="%1 dispositivos conectados")
E("booklet.devices.left_one", en="removed from 1 device on %1", de="auf 1 Gerät entfernt am %1",
  fr="retiré d’un appareil le %1", es="eliminado de 1 dispositivo el %1")
E("booklet.devices.left_many", en="removed from %1 devices, last on %2", de="auf %1 Geräten entfernt, zuletzt am %2",
  fr="retiré de %1 appareils, dernièrement le %2", es="eliminado de %1 dispositivos, la última vez el %2")
E("booklet.devices.left_all",
  en="Removed from every device (%1). You can end the coupling below.",
  de="Auf allen Geräten entfernt (%1). Sie können die Kopplung unten beenden.",
  fr="Retiré de tous les appareils (%1). Vous pouvez terminer la liaison ci-dessous.",
  es="Eliminado de todos los dispositivos (%1). Puede terminar el vínculo abajo.")
E("booklet.devices.last_answer", en="Last feedback: %1", de="Letzte Rückmeldung: %1", fr="Dernier retour : %1",
  es="Última respuesta: %1")
E("booklet.allow_feedback", en="Feedback on tasks", de="Rückmeldung zu Aufgaben", fr="Retour sur les devoirs",
  es="Respuesta a las tareas")
E("booklet.allow_feedback_hint", en="Practised: a lot, some, hardly · Works: well, so-so, not yet",
  de="Geübt: viel, etwas, kaum · Klappt: gut, geht so, noch nicht",
  fr="Travaillé : beaucoup, un peu, à peine · Ça marche : bien, moyen, pas encore",
  es="Practicado: mucho, algo, poco · Sale: bien, más o menos, aún no")
E("booklet.allow_days", en="Practice days", de="Übetage zeigen", fr="Jours de travail", es="Días de práctica")
E("booklet.allow_days_hint", en="The student taps the days he or she practised on",
  de="Der Schüler tippt an, an welchen Tagen er geübt hat",
  fr="L’élève indique les jours où il a travaillé",
  es="El alumno marca los días en que ha practicado")
E("booklet.allow_questions", en="Questions", de="Fragen", fr="Questions", es="Preguntas")
E("booklet.questions", en="Questions from Qupil Practice", de="Fragen aus Qupil Üben",
  fr="Questions de Qupil Practice", es="Preguntas de Qupil Practice")
E("booklet.end", en="End coupling", de="Kopplung beenden", fr="Mettre fin à la liaison", es="Terminar el vínculo")
E("booklet.end_confirm",
  en="The link stops working and the folder is deleted. %1's app says the coupling has ended. Tasks and notes stay here.",
  de="Der Link wird ungültig und der Ordner gelöscht. Die App von %1 zeigt, dass die Kopplung beendet ist. Aufgaben und Notizen bleiben hier erhalten.",
  fr="Le lien ne fonctionne plus et le dossier est supprimé. L’application de %1 indique que la liaison est terminée. Devoirs et notes restent ici.",
  es="El enlace deja de funcionar y la carpeta se elimina. La aplicación de %1 indica que el vínculo terminó. Tareas y notas se quedan aquí.")
E("booklet.ended_toast", en="Coupling with %1 ended", de="Kopplung mit %1 beendet", fr="Liaison avec %1 terminée",
  es="Vínculo con %1 terminado")
E("booklet.error.links", en="Your Nextcloud does not allow sharing by link. Ask its admin.",
  de="Ihre Nextcloud erlaubt kein Teilen per Link. Fragen Sie die Administration.",
  fr="Votre Nextcloud n’autorise pas le partage par lien. Demandez à l’administration.",
  es="Su Nextcloud no permite compartir por enlace. Pregunte a la administración.")
E("booklet.error.access", en="The Nextcloud refused access. Connect it again under More › Settings › Sync.",
  de="Die Nextcloud hat den Zugriff verweigert. Verbinden Sie sie unter Mehr › Einstellungen › Synchronisation neu.",
  fr="Le Nextcloud a refusé l’accès. Reconnectez-le sous Plus › Paramètres › Synchronisation.",
  es="El Nextcloud rechazó el acceso. Vuelva a conectarlo en Más › Ajustes › Sincronización.")
E("booklet.error.save", en="That could not be saved. Please try again.",
  de="Das konnte nicht gespeichert werden. Bitte noch einmal versuchen.",
  fr="L’enregistrement a échoué. Veuillez réessayer.",
  es="No se pudo guardar. Inténtelo de nuevo.")
E("booklet.error.offline", en="No connection to the Nextcloud. Try again later.",
  de="Keine Verbindung zur Nextcloud. Versuchen Sie es später noch einmal.",
  fr="Pas de connexion au Nextcloud. Réessayez plus tard.", es="Sin conexión con el Nextcloud. Inténtelo más tarde.")

E("booklet.from", en="From %1 in Qupil Practice", de="Von %1 aus Qupil Üben", fr="De %1 dans Qupil Practice",
  es="De %1 en Qupil Practice", c="Lesson-start pop-up: what the student answered")
E("booklet.question_line", en="Question: %1", de="Frage: %1", fr="Question : %1", es="Pregunta: %1")
# ---- practice book: tasks of coupled students (TaskEditor)
E("task.lesson_of", en="Lesson of %1", de="Stunde vom %1", fr="Cours du %1", es="Clase del %1",
  c="Title of the task editor; %1 is the date with weekday")
E("task.fab", en="Tasks", de="Aufgaben", fr="Devoirs", es="Tareas",
  c="Button at a student coupled with the practice book (instead of Note)")
E("task.none", en="No tasks yet", de="Noch keine Aufgaben", fr="Aucune tâche pour l’instant",
  es="Aún no hay tareas", c="Empty practice-task card in test mode")
E("task.save", en="Save", de="Speichern", fr="Enregistrer", es="Guardar")
E("task.add", en="Task", de="Aufgabe", fr="Devoir", es="Tarea", c="Button above the keyboard with a plus: a new task")
E("task.add_more", en="Another task", de="Weitere Aufgabe", fr="Autre devoir", es="Otra tarea")
E("task.add_hint", en="Hint", de="Hinweis", fr="Conseil", es="Consejo", c="Button above the keyboard with a plus: a new hint")
E("task.private", en="Private", de="Privat", fr="Privé", es="Privado", c="Button above the keyboard: the private note")
E("task.title", en="Task", de="Aufgabe", fr="Devoir", es="Tarea")
E("task.title_placeholder", en="Task, e.g. Bourrée bars 17–24", de="Aufgabe, z. B. Bourrée Takt 17–24",
  fr="Devoir, p. ex. Bourrée mesures 17–24", es="Tarea, p. ej. Bourrée compases 17–24")
E("task.hint", en="Hint", de="Hinweis", fr="Conseil", es="Consejo")
E("task.hint_placeholder", en="Hint – Enter: the next one", de="Hinweis – Enter: nächster",
  fr="Conseil – Entrée : le suivant", es="Consejo – Intro: el siguiente")
E("task.kind.practice", en="Practise", de="Üben", fr="Travailler", es="Practicar",
  c="Kind of a task: the student says how it went")
E("task.kind.todo", en="To do", de="Erledigen", fr="À faire", es="Por hacer",
  c="Kind of a task (get the music): the student only ticks it")
E("task.remove", en="Remove task", de="Aufgabe entfernen", fr="Retirer le devoir", es="Quitar la tarea")
E("task.open_since", en="open since %1", de="offen seit %1", fr="ouvert depuis le %1", es="pendiente desde %1")
E("task.done", en="Done", de="Erledigt", fr="Terminé", es="Hecho")
E("task.for_all", src="Tasks for all %n students",
  en=["Tasks for %n student", "Tasks for all %n students"],
  de=["Aufgaben für %n Schüler", "Aufgaben für alle %n Schüler"],
  fr=["Devoirs pour %n élève", "Devoirs pour les %n élèves"],
  es=["Tareas para %n alumno", "Tareas para los %n alumnos"])
E("task.for_all_hint", en="Each student gets their own and answers for themselves. What is changed is changed for those who already have it.",
  de="Jeder bekommt eigene Aufgaben und gibt eigene Rückmeldung. Geändertes gilt bei allen, die es schon haben.",
  fr="Chacun reçoit les siens et répond pour lui-même. Une modification vaut pour ceux qui l’ont déjà.",
  es="Cada uno recibe las suyas y responde por sí mismo. Un cambio vale para quienes ya lo tienen.")
E("task.plan_hint", en="Planned as tasks: after the lesson, what was covered becomes the student's tasks.",
  de="Als Aufgaben geplant: Nach der Stunde wird, was dran war, zu den Aufgaben des Schülers.",
  fr="Préparé en devoirs : après le cours, ce qui a été travaillé devient les devoirs de l’élève.",
  es="Planificado como tareas: después de la clase, lo trabajado pasa a ser las tareas del alumno.")
E("plan.finish.private", en="Keep %1 private", de="„%1“ privat halten", fr="Garder « %1 » privé",
  es="Mantener «%1» en privado", c="Lock at a block of the plan: it goes into the private note, not to the student")
E("task.private_add", en="Add a private note", de="Private Notiz hinzufügen", fr="Ajouter une note privée",
  es="Añadir una nota privada")
E("task.private_label", en="Private note", de="Private Notiz", fr="Note privée", es="Nota privada")
E("task.private_hint", en="Only for you – it is never shown in Qupil Practice.",
  de="Nur für Sie – erscheint nie in Qupil Üben.", fr="Pour vous seul – n’apparaît jamais dans Qupil Practice.",
  es="Solo para usted: nunca aparece en Qupil Practice.")
E("task.feedback.practiced", en="Practised: %1", de="Geübt: %1", fr="Travaillé : %1", es="Practicado: %1")
E("task.feedback.works", en="Works: %1", de="Klappt: %1", fr="Ça marche : %1", es="Sale: %1")
E("task.feedback.done", en="Reported as done", de="Als erledigt gemeldet", fr="Signalé comme fait",
  es="Marcado como hecho")
E("task.practiced.3", en="a lot", de="viel", fr="beaucoup", es="mucho")
E("task.practiced.2", en="some", de="etwas", fr="un peu", es="algo")
E("task.practiced.1", en="hardly", de="kaum", fr="à peine", es="poco")
E("task.works.3", en="well", de="gut", fr="bien", es="bien")
E("task.works.2", en="so-so", de="geht so", fr="moyen", es="más o menos")
E("task.works.1", en="not yet", de="noch nicht", fr="pas encore", es="aún no")
E("note.save_for_all", src="Save for all %n students",
  en=["Save for %n student", "Save for all %n students"],
  de=["Für %n Schüler speichern", "Für alle %n Schüler speichern"],
  fr=["Enregistrer pour %n élève", "Enregistrer pour les %n élèves"],
  es=["Guardar para %n alumno", "Guardar para los %n alumnos"],
  c="Switch in the note editor of group lessons.")
E("note.change_for_all", src="Change for all %n students who have it",
  en=["Change for %n student who has it", "Change for all %n students who have it"],
  de=["Bei %n Schüler mit diesem Eintrag ändern", "Bei allen %n Schülern mit diesem Eintrag ändern"],
  fr=["Modifier pour %n élève qui l’a", "Modifier pour les %n élèves qui l’ont"],
  es=["Cambiar para %n alumno que lo tiene", "Cambiar para los %n alumnos que lo tienen"],
  c="Switch in the editor of a group's note, plan or piece that is there already: who joined the group later has none.")
E("note.save_for_all_hint", en="The default can be changed in the settings",
  de="Voreinstellung in den Einstellungen", fr="Valeur par défaut modifiable dans les paramètres",
  es="El valor predeterminado se puede cambiar en los ajustes")
E("note.placeholder", en="Note for today’s lesson. After an empty line a block begins; its first line is the heading.",
  de="Notiz zur heutigen Stunde. Nach einer Leerzeile beginnt ein Block; seine erste Zeile ist die Überschrift.",
  fr="Note pour le cours d’aujourd’hui. Après une ligne vide commence un bloc ; sa première ligne en est le titre.",
  es="Nota para la clase de hoy. Tras una línea vacía empieza un bloque; su primera línea es el título.")
E("note.hint.blocks", en="After an empty line a block begins; its first line is the heading, and the note shows each block as one line to unfold.",
  de="Nach einer Leerzeile beginnt ein Block; seine erste Zeile ist die Überschrift, und die Notiz zeigt jeden Block als eine Zeile zum Aufklappen.",
  fr="Après une ligne vide commence un bloc ; sa première ligne en est le titre, et la note affiche chaque bloc sur une ligne à déplier.",
  es="Tras una línea vacía empieza un bloque; su primera línea es el título, y la nota muestra cada bloque en una línea para desplegar.")
E("format.bold", en="Bold", de="Fett", fr="Gras", es="Negrita")
E("format.italic", en="Italic", de="Kursiv", fr="Italique", es="Cursiva")
E("format.underline", en="Underline", de="Unterstrichen", fr="Souligné", es="Subrayado")
E("format.text_color", en="Text color", de="Textfarbe", fr="Couleur du texte", es="Color del texto")

# ---------------------------------------------------------------- pieces
E("piece.add", old="&Add new Piece", en="Add new piece", fr="Ajouter un morceau", es="Añadir obra")
E("piece.delete", old="&Delete Piece", en="Delete piece", fr="Supprimer le morceau", es="Eliminar obra")
E("piece.required",
  old="You have to complete at least the fields \"Composer\" and \"Title\" to add the entry!",
  en="Please fill in at least “Composer” and “Title” to add the entry.",
  fr="Veuillez renseigner au moins « Compositeur » et « Titre » pour ajouter l’entrée.",
  es="Rellene al menos “Compositor” y “Título” para añadir la entrada.")
E("piece.status.planned", old="Planned", en="Planned", fr="Prévu", es="Planificada")
E("piece.status.in_progress", old="In Progress", en="In progress", fr="En cours", es="En curso")
E("piece.status.paused", old="Paused", en="Paused", fr="En pause", es="En pausa")
E("piece.status.ready", old="Ready for Concert", en="Ready to perform", fr="Prêt pour l’audition",
  es="Lista para audición")
E("piece.status.finished", old="Finished", en="Finished", fr="Terminé", es="Terminada")
E("piece.change_status", en="Change status", de="Status ändern", fr="Modifier le statut",
  es="Cambiar estado")
E("piece.add_to_event", en="Add to event", de="Zu Veranstaltung hinzufügen",
  fr="Ajouter à un événement", es="Añadir a un evento")
E("piece.delete_for_all", en="Delete (for all students)", de="Löschen (für alle Schüler)",
  fr="Supprimer (pour tous les élèves)", es="Eliminar (para todos los alumnos)")
E("piece.filter_status", en="Filter by status", de="Nach Status filtern", fr="Filtrer par statut",
  es="Filtrar por estado")

# ---------------------------------------------------------------- activities
E("activity.regular.heading", old="Regular (e.g. Ensembles):", en="Regular (e.g. ensembles):",
  fr="Régulières (p. ex. ensembles) :", es="Regulares (p. ej., conjuntos):")
E("activity.irregular.heading", old="Irregular (e.g. Concerts, Competitions):",
  en="One-off (e.g. recitals, competitions):", fr="Ponctuelles (p. ex. auditions, concours) :",
  es="Puntuales (p. ej., audiciones, concursos):")
E("activity.regular", old="Regular activities", en="Regular activities", fr="Activités régulières",
  es="Actividades regulares")
E("activity.irregular", old="Irregular activities", en="One-off activities", fr="Activités ponctuelles",
  es="Actividades puntuales")
E("activity.type.ensemble", old="Ensemble", en="Ensemble", fr="Ensemble", es="Conjunto")
E("activity.type.theory", old="Theory lesson", en="Music theory", fr="Formation musicale",
  es="Lenguaje musical")
E("activity.type.coaching", old="Coaching with pianists", en="Accompanist rehearsal",
  fr="Travail avec pianiste accompagnateur", es="Ensayo con pianista acompañante")
E("activity.type.solo", old="Solo Recital", en="Solo performance", fr="Prestation en solo",
  es="Actuación solista", merged=["(code) Solo-Vortrag"],
  note="1.4.1 zeigte in der Aktivitätenliste hartkodiert „Solo-Vortrag“, im Auswahlfeld „Solo-Beitrag“; übernommen ist „Solo-Beitrag“")
E("activity.type.ensemble_participation", old="Ensemble Recital", en="Ensemble participation",
  fr="Participation à un ensemble", es="Participación en un conjunto",
  merged=["(code) Ensemble-Mitwirkung"],
  note="1.4.1 zeigte in der Aktivitätenliste hartkodiert „Ensemble-Mitwirkung“; übernommen ist „Ensemblemitwirkung“")

# ---------------------------------------------------------------- instruments
E("instruments.title", old="Instrumenten Manager - Qupil", en="Instrument manager",
  fr="Gestionnaire d’instruments", es="Gestor de instrumentos")
E("instruments.tab.students", old="Pupils - Instruments", en="Students – instruments",
  fr="Élèves – instruments", es="Alumnos – instrumentos")
E("instruments.tab.instrument_count", old="Instruments - Number", en="Instruments – count",
  fr="Instruments – nombre", es="Instrumentos – cantidad")
E("instruments.tab.size_count", old="Sizes - Number", en="Sizes – count", fr="Tailles – nombre",
  es="Tamaños – cantidad")
E("instruments.statistics", old="Statistic", en="Statistics", fr="Statistiques", es="Estadísticas")
E("instruments.label.rental_count", old="Rental Instruments:", en="Rental instruments:",
  fr="Instruments en location :", es="Instrumentos de alquiler:")
E("instruments.next_size", old="Next size required", en="Next size needed",
  fr="Taille suivante nécessaire", es="Siguiente tamaño necesario", merged=["Next Size needed", "Next size required:"])
E("instruments.inventory_list", old="Rental instrument inventory list", en="Rental instrument inventory",
  fr="Inventaire des instruments en location", es="Inventario de instrumentos de alquiler", merged=["Rental Instruments Inventory List ..."])
E("common.rental_instrument", old="Rental Instrument", en="Rental instrument",
  fr="Instrument en location", es="Instrumento de alquiler")

# ---------------------------------------------------------------- sheet music library
E("library.title", old="Music Library - Qupil", en="Sheet music library", fr="Bibliothèque de partitions",
  es="Biblioteca de partituras")
E("library.col.index", old="Index", en="No.", fr="N°", es="N.º", c="Inventory number column.")
E("library.col.author", old="Composer / Author", en="Composer / author", fr="Compositeur / auteur",
  es="Compositor / autor", merged=["Composer / Author:"])
E("library.col.publisher", old="Publisher", en="Publisher", fr="Éditeur", es="Editorial", merged=["Publisher:"])
E("library.tab.available", old="Available", en="Available", fr="Disponibles", es="Disponibles",
  c="Sheet music that is not lent out.")
E("library.tab.loaned", old="Loaned", en="On loan", fr="Prêtées", es="Prestadas")
E("library.col.lent_to", old="Lent to", en="Lent to", fr="Prêtée à", es="Prestada a")
E("library.col.lent_on", old="Lent on", en="Lent on", fr="Prêtée le", es="Prestada el",
  merged=["Loaned at"])
E("library.lend_to", old="Give selection to", en="Lend selection to", fr="Prêter la sélection à",
  es="Prestar la selección a")
E("library.returned", old="Selection returned by the pupil", en="Selection returned by student",
  fr="Sélection rendue par l’élève", es="Selección devuelta por el alumno",
  merged=["Selection &Returned by the Pupil"])
E("library.required",
  old="You must complete all fields (composer / author, title, publisher) \nto add the entry!",
  en="Please fill in all fields (composer / author, title, publisher) to add the entry.",
  fr="Veuillez renseigner tous les champs (compositeur / auteur, titre, éditeur) pour ajouter l’entrée.",
  es="Rellene todos los campos (compositor / autor, título, editorial) para añadir la entrada.")

# ---------------------------------------------------------------- events / recitals
E("event.manager.title", old="Event Manager - Qupil", en="Event manager",
  fr="Gestionnaire d’événements", es="Gestor de eventos", merged=["&Event Manager"])
E("event.tab.ready", old="&Ready for Concert", en="Pieces ready to perform",
  fr="Morceaux prêts pour l’audition", es="Obras listas para audición")
E("event.filter.location", old="Show pupils from:", en="Show students from:",
  fr="Afficher les élèves de :", es="Mostrar alumnos de:", c="Followed by a lesson location.")
E("event.filter.location_alt", old="Show students from this location:",
  en="Show students from this location:", fr="Afficher les élèves de ce lieu :",
  es="Mostrar alumnos de este lugar:")
E("event.col.student_age_instrument", old="Pupil (Age) - Instrument", en="Student (age) – instrument",
  fr="Élève (âge) – instrument", es="Alumno (edad) – instrumento")
E("event.col.musician_age_instrument", old="Musician (Age) - Instrument",
  en="Performer (age) – instrument", fr="Musicien (âge) – instrument",
  es="Intérprete (edad) – instrumento")
E("event.document", old="&Document ...", en="Document…", fr="Document…", es="Documento…")
E("event.archive_delete", old="Archive and Delete", en="Archive and delete", fr="Archiver et supprimer",
  es="Archivar y eliminar")
E("event.add_external", old="Add External Contribution ...", en="Add external contribution…",
  fr="Ajouter une prestation externe…", es="Añadir participación externa…")
E("event.delete.title", old="Delete Event", en="Delete event", fr="Supprimer l’événement",
  es="Eliminar evento")
E("event.delete.confirm", old="Do you really want to delete the event: \"%1\" ?",
  en="Do you really want to delete the event “%1”?",
  fr="Voulez-vous vraiment supprimer l’événement « %1 » ?",
  es="¿Seguro que desea eliminar el evento “%1”?", c="%1 = name of the event")
E("event.organizer", old="Organiser", en="Organizer", fr="Organisateur", es="Organizador", merged=["Organiser:"])
E("event.accompanist", old="Accompanist", en="Accompanist", fr="Accompagnateur", es="Acompañante", merged=["Accompanist:"])
E("event.net_playing_time", old="Pure playing time", en="Net playing time",
  fr="Durée de jeu effective", es="Tiempo neto de interpretación")
E("event.estimated_total", old="Estimated total duration", en="Estimated total duration",
  fr="Durée totale estimée", es="Duración total estimada")
E("event.state.planned", old="planned", en="Planned", fr="Prévu", es="Planificado")
E("event.state.done", old="done", en="Done", fr="Terminé", es="Realizado")
E("event.add.title", old="Add Concert - Qupil", en="Add event", fr="Ajouter un événement",
  es="Añadir evento")
E("event.edit", en="Edit event", de="Veranstaltung bearbeiten", fr="Modifier l’événement",
  es="Editar evento")
E("event.external.title", old="Add External Concert Music - Qupil", en="Add external contribution",
  fr="Ajouter une prestation externe", es="Añadir participación externa")
E("event.external.musicians", old="Musicians:", en="Performers:", fr="Musiciens :", es="Intérpretes:")
E("event.external.format_hint", old="__HTML_FORMAT__",
  de="Format: Name, Vorname (Alter) - Instrument",
  en="Format: last name, first name (age) – instrument",
  fr="Format : nom, prénom (âge) – instrument",
  es="Formato: apellidos, nombre (edad) – instrumento",
  note="Aus dem HTML-Hinweistext des Designers extrahiert")
E("event.external.required",
  old="You need to fill at least the fields \"Composer\", \"Title\" und \"Musicians\"\nto add the entry!",
  en="Please fill in at least “Composer”, “Title” and “Performers” to add the entry.",
  fr="Veuillez renseigner au moins « Compositeur », « Titre » et « Musiciens » pour ajouter l’entrée.",
  es="Rellene al menos “Compositor”, “Título” e “Intérpretes” para añadir la entrada.")
E("event.external_badge", en="External", de="Extern", fr="Externe", es="Externa",
  c="Badge for a contribution by performers who are not your students.")
E("event.select_pieces.title", old="Concert Music Selection - Qupil", en="Select pieces",
  fr="Choisir des morceaux", es="Seleccionar obras")
E("event.select_pieces.hint", old="Please select one or more pieces to add to the current concert!",
  en="Select one or more pieces to add to this event.",
  fr="Sélectionnez un ou plusieurs morceaux à ajouter à cet événement.",
  es="Seleccione una o varias obras para añadirlas a este evento.")
E("event.finish.title", old="Automatic Functions - Qupil", en="Automatic actions",
  fr="Actions automatiques", es="Acciones automáticas")
E("event.finish.intro",
  old="Qupil can perform some automatic functions to assist you. Please select which functions should be executed:",
  en="Qupil can carry out a few actions automatically for you. Please choose which ones to run:",
  fr="Qupil peut effectuer automatiquement quelques actions pour vous. Choisissez celles à exécuter :",
  es="Qupil puede realizar algunas acciones automáticamente. Elija cuáles desea ejecutar:")
E("event.finish.activities",
  old="For each participant, the event is automatically entered as a one-time activity.  \nDo you want to use this feature?",
  en="The event is entered as a one-off activity for every participant.\nDo you want to use this feature?",
  fr="L’événement est ajouté comme activité ponctuelle pour chaque participant.\nVoulez-vous utiliser cette fonction ?",
  es="El evento se registra como actividad puntual para cada participante.\n¿Desea usar esta función?")
E("event.finish.pieces",
  old="The status of the performed music pieces is automatically set to \"completed\" for each participant.\nDo you want to use this feature?",
  en="The status of the performed pieces is set to “finished” for every participant.\nDo you want to use this feature?",
  fr="Le statut des morceaux joués passe à « terminé » pour chaque participant.\nVoulez-vous utiliser cette fonction ?",
  es="El estado de las obras interpretadas pasa a “terminada” para cada participante.\n¿Desea usar esta función?",
  note="Deutsch sagt „abgeschlossen“, der Werkstatus heißt aber „Beendet“ (Wortlaut belassen)")
E("event.program.doc_title", old="Program overview for events", en="Event program",
  fr="Programme de l’événement", es="Programa del evento")
E("event.program.heading", old="Program for", en="Program for “%1”", de="Programmübersicht für \"%1\"",
  fr="Programme de « %1 »", es="Programa de “%1”", c="%1 = name of the event",
  note="Fragment „Programmübersicht für“ mit Platzhalter für den Namen")
E("event.program.col_piece", old="Music Piece / Movements", en="Piece / movements",
  fr="Morceau / mouvements", es="Obra / movimientos")
E("event.export_program", en="Program as PDF", de="Programm als PDF", fr="Programme en PDF",
  es="Programa en PDF")
E("event.duration_breakdown", en="Includes %1 min of presentation and %2 min per contribution",
  de="inkl. %1 Min. Moderation und %2 Min. je Beitrag",
  fr="Dont %1 min de présentation et %2 min par prestation",
  es="Incluye %1 min de presentación y %2 min por participación", c="%1, %2 = minutes")

# ---------------------------------------------------------------- candidates
E("candidates.recital.title", old="Concert Candidates - Qupil", en="Recital candidates",
  fr="Candidats aux auditions", es="Candidatos a audición")
E("candidates.recital.col_last", old="Last Concert Ago", en="Last recital", fr="Dernière audition",
  es="Última audición",
  c="Column header. The cells show e.g. '3 months ago' (candidates.ago.months); the German header already contains 'vor'.")
E("candidates.ago.months", old="%1 months", src="%n month(s) ago",
  en=["%n month ago", "%n months ago"], de=["%n Monat", "%n Monaten"],
  fr=["il y a %n mois", "il y a %n mois"], es=["hace %n mes", "hace %n meses"],
  c="Time since the last recital.", note="Plural ergänzt; „vor“ steckt im Spaltentitel")
E("candidates.ago.days", old="%1 days", src="%n day(s) ago",
  en=["%n day ago", "%n days ago"], de=["%n Tag", "%n Tagen"],
  fr=["il y a %n jour", "il y a %n jours"], es=["hace %n día", "hace %n días"],
  c="Time since the last recital.", note="Plural ergänzt")
E("candidates.recital.found", old="The following overdue concert candidates were identified:",
  en="The following overdue recital candidates were found:",
  fr="Les candidats aux auditions suivants sont en retard :",
  es="Se han encontrado los siguientes candidatos a audición pendientes:")
E("candidates.recital.none", old="There are currently no overdue concert candidates.<br><br>Good job!",
  en="There are currently no overdue recital candidates.\n\nGood job!",
  fr="Aucun candidat aux auditions en retard pour le moment.\n\nBeau travail !",
  es="Actualmente no hay candidatos a audición pendientes.\n\n¡Buen trabajo!")
E("candidates.recital.total", old="Total <b>%1</b> overdue Pupils", src="%n overdue student(s) in total",
  en=["%n overdue student in total", "%n overdue students in total"],
  de=["Insgesamt %n überfälliger Schüler", "Insgesamt %n überfällige Schüler"],
  fr=["%n élève en retard au total", "%n élèves en retard au total"],
  es=["%n alumno pendiente en total", "%n alumnos pendientes en total"],
  note="HTML entfernt, Plural ergänzt")
E("candidates.recital.add_reminder", old="Set up reminder for concert activity",
  en="Set up reminder about recital activity", fr="Créer un rappel concernant les auditions",
  es="Crear recordatorio sobre audiciones")
E("candidates.recital.reminder_text", old="Speak about concert activity!",
  en="Talk about performing in a recital!", fr="Parler de la participation aux auditions !",
  es="¡Hablar de participar en una audición!", c="Default text of the created reminder.")
E("candidates.recital.reminder_created",
  old="Reminder concerning \"concert activity\"<br>set up for the pupil <i><b>%1</b></i>",
  en="Reminder about “recital activity” set up for %1.",
  fr="Rappel « auditions » créé pour %1.",
  es="Recordatorio sobre “audiciones” creado para %1.", c="%1 = student name")
E("candidates.ensemble.title", old="Ensemble Candidates - Qupil", en="Ensemble candidates",
  fr="Candidats aux ensembles", es="Candidatos a conjunto")
E("candidates.ensemble.col_last", old="Last Ensemble Participation", en="Last ensemble participation",
  fr="Dernière participation à un ensemble", es="Última participación en un conjunto")
E("candidates.ensemble.found", old="The following students are currently not active in any ensemble:",
  en="The following students are currently not active in any ensemble:",
  fr="Les élèves suivants ne participent actuellement à aucun ensemble :",
  es="Los siguientes alumnos no participan actualmente en ningún conjunto:")
E("candidates.ensemble.none", old="Currently all students are active in ensembles.<br><br>Good job!",
  en="All students are currently active in ensembles.\n\nGood job!",
  fr="Tous les élèves participent actuellement à un ensemble.\n\nBeau travail !",
  es="Actualmente todos los alumnos participan en conjuntos.\n\n¡Buen trabajo!")
E("candidates.ensemble.total",
  old="Total <span style='color:red; font-weight:600;'>%1</span> inactive pupils | <span style='color:green; font-weight:600;'>%2</span> pupils are active in ensembles",
  en="Total: %1 inactive students | %2 students active in ensembles",
  fr="Au total : %1 élèves inactifs | %2 élèves actifs dans un ensemble",
  es="Total: %1 alumnos inactivos | %2 alumnos activos en conjuntos",
  c="%1, %2 = numbers. The UI highlights them itself.", note="HTML-Farben entfernt")
E("candidates.ensemble.add_reminder", old="Set up reminder for ensemble activity",
  en="Set up reminder about ensemble activity", fr="Créer un rappel concernant les ensembles",
  es="Crear recordatorio sobre conjuntos")
E("candidates.ensemble.reminder_text", old="Speak about ensemble activity!",
  en="Talk about joining an ensemble!", fr="Parler de la participation à un ensemble !",
  es="¡Hablar de participar en un conjunto!", c="Default text of the created reminder.")
E("candidates.ensemble.reminder_created",
  old="Reminder concerning \"ensemble activity\"<br>set up for the pupil <i><b>%1</b></i>",
  en="Reminder about “ensemble activity” set up for %1.",
  fr="Rappel « ensembles » créé pour %1.",
  es="Recordatorio sobre “conjuntos” creado para %1.", c="%1 = student name")

# ---------------------------------------------------------------- reminders
E("reminders.title", old="Reminder - Qupil", en="Reminders", fr="Rappels", es="Recordatorios")
E("reminders.col.text", old="Reminder", en="Reminder", fr="Rappel", es="Recordatorio")
E("reminders.col.mode", old="Mode", en="When", fr="Quand", es="Cuándo")
E("reminders.col.sound", old="Sound", en="Sound", fr="Son", es="Sonido")
E("reminder.mode.startup", old="At program start", en="When Qupil starts", fr="Au démarrage de Qupil",
  es="Al iniciar Qupil")
E("reminder.mode.every_lesson", old="At every lesson", en="At the start of every lesson",
  fr="Au début de chaque cours", es="Al comienzo de cada clase")
E("reminder.mode.student", old="At the pupil", en="For student “%1”", de="Bei dem Schüler: \"%1\"",
  fr="Pour l’élève « %1 »", es="Para el alumno “%1”", c="%1 = student name",
  note="Fragment „Bei dem Schüler“ mit Platzhalter (so wurde es angezeigt)")
E("reminder.edit.title", old="Edit Reminder - Qupil", en="Edit reminder", fr="Modifier le rappel",
  es="Editar recordatorio")
E("reminder.label.text", old="Reminder Text:", en="Reminder text:", fr="Texte du rappel :",
  es="Texto del recordatorio:")
E("reminder.label.mode", old="Reminder Mode", en="When to remind", fr="Quand rappeler",
  es="Cuándo recordar")
E("reminder.mode.startup_long", old="Remember at programm start", en="Remind me when Qupil starts",
  fr="Me le rappeler au démarrage de Qupil", es="Recordármelo al iniciar Qupil")
E("reminder.mode.every_lesson_long", old="Remember at the beginning of each lesson",
  en="Remind me at the start of each lesson", fr="Me le rappeler au début de chaque cours",
  es="Recordármelo al comienzo de cada clase")
E("reminder.mode.student_long", old="Remember only with the following student:",
  en="Remind me only for this student:", fr="Me le rappeler uniquement pour cet élève :",
  es="Recordármelo solo para este alumno:")
E("reminder.play_sound", old="Play sound file while displaying the reminder",
  en="Play a sound when the reminder appears", fr="Jouer un son à l’affichage du rappel",
  es="Reproducir un sonido al mostrar el recordatorio")
E("reminder.text_required", old="Please enter a reminder text to use the function!",
  en="Please enter a reminder text.", fr="Veuillez saisir le texte du rappel.",
  es="Introduzca el texto del recordatorio.")
E("reminder.error.list", old="The following error occurred while reading the reminder list",
  en="The following error occurred while loading the reminders",
  fr="L’erreur suivante s’est produite lors du chargement des rappels",
  es="Se produjo el siguiente error al cargar los recordatorios",
  c="The error text follows on the next line.")
E("reminder.error.load", old="The following error occurred while loading the data",
  en="The following error occurred while loading the data",
  fr="L’erreur suivante s’est produite lors du chargement des données",
  es="Se produjo el siguiente error al cargar los datos", c="The error text follows on the next line.")
E("reminder.error.delete", old="The following error occurred while deleting the reminder",
  en="The following error occurred while deleting the reminder",
  fr="L’erreur suivante s’est produite lors de la suppression du rappel",
  es="Se produjo el siguiente error al eliminar el recordatorio",
  c="The error text follows on the next line.")
E("reminder.error.save", old="The following error occurred while entering the reminder",
  en="The following error occurred while saving the reminder",
  fr="L’erreur suivante s’est produite lors de l’enregistrement du rappel",
  es="Se produjo el siguiente error al guardar el recordatorio",
  c="The error text follows on the next line.")
E("reminder.heading", code="Erinnerung:", de="Erinnerung:", en="Reminder:", fr="Rappel :",
  es="Recordatorio:", note="In 1.4.1 hartkodiert (mainwindowimpl.cpp)")
E("reminder.alert_title", en="Reminder: %1", de="Erinnerung: %1", fr="Rappel : %1", es="Recordatorio: %1",
  c="Title of a system notification. %1 = lesson name; more lessons follow after a comma.")
E("reminder.mode.lesson", en="For lesson “%1”", de="Bei dem Unterricht: \"%1\"", fr="Pour le cours «\u00a0%1\u00a0»",
  es="Para la clase “%1”", c="When a reminder comes; %1 = lesson name")
E("reminder.mode.lesson_day", en="For lesson “%1” (%2)", de="Bei dem Unterricht: \"%1\" (%2)", fr="Pour le cours «\u00a0%1\u00a0» (%2)",
  es="Para la clase “%1” (%2)", c="%1 = lesson name, %2 = short day and time, e.g. Fr 16:00")
E("reminder.mode.lesson_long", en="Remind me only at this lesson", de="Nur bei folgendem Unterricht erinnern",
  fr="Me le rappeler uniquement à ce cours", es="Recordármelo solo en esta clase", c="Choice in the reminder editor")
E("reminder.mode.student_hint", en="at every lesson of the student", de="in jedem seiner Unterrichte",
  fr="à chaque cours de l’élève", es="en cada clase del alumno", c="Small line under 'only for this student'")
E("reminder.mode.lesson_hint", en="only there, e.g. only at the quartet or only at an individual lesson",
  de="nur dort, z. B. nur im Quartett oder nur im Einzelunterricht",
  fr="seulement là, p. ex. seulement au quatuor ou au cours individuel",
  es="solo allí, p. ej. solo en el cuarteto o en la clase individual", c="Small line under 'only at this lesson'")
E("reminder.for_lesson", en="Reminder for this lesson:", de="Erinnerung für diesen Unterricht:", fr="Rappel pour ce cours\u00a0:",
  es="Recordatorio para esta clase:", c="Heading in the pop-up at the start of a lesson")
E("reminder.only_this_lesson", en="Only at this lesson", de="Nur bei diesem Unterricht", fr="Uniquement à ce cours",
  es="Solo en esta clase", c="Under a reminder that belongs to one lesson")
E("reminder.only_lesson_day", en="Only at the lesson on %1", de="Nur im Unterricht am %1", fr="Uniquement au cours du %1",
  es="Solo en la clase del %1", c="Above a reminder on the student's page; %1 = short day and time, e.g. Tu 14:00")
E("lesson.time.end_before_start", en="The end must be after the start.", de="Das Ende muss nach dem Beginn liegen.",
  fr="La fin doit être après le début.", es="El final debe ser posterior al inicio.",
  c="Lesson editor, below start and end: shown instead of the length; saving is not possible")
E("textmenu.cut", en="Cut", de="Ausschneiden", fr="Couper", es="Cortar", c="Menu over selected text (touch)")
E("textmenu.copy", en="Copy", de="Kopieren", fr="Copier", es="Copiar", c="Menu over selected text (touch)")
E("textmenu.paste", en="Paste", de="Einsetzen", fr="Coller", es="Pegar", c="Menu over selected text or the cursor (touch)")
E("textmenu.select", en="Select", de="Auswählen", fr="Sélectionner", es="Seleccionar", c="Menu at the cursor: select the word (touch)")
E("textmenu.select_all", en="Select All", de="Alles auswählen", fr="Tout sélectionner", es="Seleccionar todo", c="Menu at the cursor or selection (touch)")
E("textmenu.handle_start", en="Start of selection", de="Anfang der Auswahl", fr="Début de la sélection", es="Inicio de la selección", c="Accessible name of the handle at the start of selected text")
E("textmenu.handle_end", en="End of selection", de="Ende der Auswahl", fr="Fin de la sélection", es="Fin de la selección", c="Accessible name of the handle at the end of selected text")
E("lessonpick.search", en="Search students or lessons", de="Schüler oder Unterricht suchen",
  fr="Chercher un élève ou un cours", es="Buscar alumno o clase", c="Search field in the list of lessons to choose from")
E("lessonpick.today", en="Today · %1", de="Heute · %1", fr="Aujourd’hui · %1", es="Hoy · %1",
  c="Heading of today's lessons in the list of lessons; %1 = weekday")
E("lessonpick.minutes", en="%1 min", de="%1 Min", fr="%1 min", es="%1 min", c="Length of a lesson, e.g. 45 Min")
E("lessonpick.with", en="with %1", de="mit %1", fr="avec %1", es="con %1",
  c="In a search result: the student found in this group or ensemble")
E("lessonpick.none", en="No lesson found.", de="Kein Unterricht gefunden.", fr="Aucun cours trouvé.", es="No se encontró ninguna clase.")
E("loans.returned", en="“%1” is back in the library", de="„%1“ ist zurück in der Bibliothek",
  fr="«\u00a0%1\u00a0» est de retour à la bibliothèque", es="“%1” ha vuelto a la biblioteca",
  c="Message after tapping 'Returned' on a student's page; %1 = title of the sheet music")
E("reminder.for_student", old="Reminder for the pupil ", en="Reminder for student “%1”:",
  de="Erinnerung für den Schüler \"%1\":", fr="Rappel pour l’élève « %1 » :",
  es="Recordatorio para el alumno “%1”:", c="%1 = student name",
  note="Fragment mit Platzhalter (so wurde es angezeigt)")
E("reminder.done", en="Done – delete the reminder", de="Erledigt – Erinnerung löschen",
  fr="Fait – supprimer le rappel", es="Hecho: borrar el recordatorio",
  c="Tick next to a student's reminder on the student's page (tooltip and screen reader).")
E("reminder.done_remove", old="Done? - Reminder will be removed!",
  en="Done? The reminder will be removed.", fr="Terminé ? Le rappel sera supprimé.",
  es="¿Hecho? El recordatorio se eliminará.", c="Checkbox in the reminder popup.")
E("reminder.created", old="Reminder set up", en="Reminder set up", fr="Rappel créé",
  es="Recordatorio creado")

# ---------------------------------------------------------------- birthdays
E("birthday.today", en="Birthday today", de="Heute Geburtstag", fr="Anniversaire aujourd’hui", es="Cumpleaños hoy",
  c="Band at the student and in the running lesson")
E("birthday.past", en="Had a birthday", de="Hatte Geburtstag", fr="A eu son anniversaire", es="Ha cumplido años",
  c="Since the last lesson; neutral, not “congratulate!”")
E("birthday.today_text", en="%1 turns %2 today.", de="%1 wird heute %2 Jahre alt.",
  fr="%1 fête ses %2 ans aujourd’hui.", es="%1 cumple %2 años hoy.", c="%1 = forename, %2 = age")
E("birthday.past_text", en="%1 had a birthday on %2 and turned %3.", de="%1 hatte am %2 Geburtstag und ist %3 geworden.",
  fr="%1 a eu %3 ans le %2.", es="%1 cumplió %3 años el %2.",
  c="%1 = forename, %2 = weekday (last week) or date, %3 = age")
E("birthday.past_short", en="%1 turned %3 on %2", de="%1 ist am %2 %3 geworden", fr="%1 a eu %3 ans le %2",
  es="%1 cumplió %3 el %2", c="Running lesson; %1 = forename, %2 = weekday or date, %3 = age")
E("birthday.several", en="Birthdays", de="Geburtstage", fr="Anniversaires", es="Cumpleaños",
  c="Running lesson with several birthdays")
E("birthday.several_today", en="today %1", de="heute %1", fr="aujourd’hui %1", es="hoy %1",
  c="%1 = forenames with age: Lena (11)")
E("birthday.several_past", en="since the last lesson: %1", de="seit der letzten Stunde: %1",
  fr="depuis le dernier cours : %1", es="desde la última clase: %1",
  c="Running lesson, title birthday.several; %1 = forenames with age: Paul (14), Hannah (13)")
E("birthday.row_today", en="Birthday today · turns %1", de="Heute Geburtstag · wird %1",
  fr="Anniversaire aujourd’hui · %1 ans", es="Cumpleaños hoy · cumple %1", c="Lesson view, under the name")
E("birthday.row_past", en="Had a birthday · turned %2 on %1", de="Hatte Geburtstag · am %1 %2 geworden",
  fr="A eu son anniversaire · %2 ans le %1", es="Ha cumplido años · %2 el %1",
  c="Lesson view; %1 = weekday or date, %2 = age")
E("birthday.greeted", en="Congratulated", de="Gratuliert", fr="Félicité", es="Felicitado",
  c="Tick: the birthday note is put away until the next birthday")
E("birthday.section_past", en="Had their birthday", de="Hatten Geburtstag", fr="Ont eu leur anniversaire",
  es="Cumplieron años")
E("birthday.section_soon", en="Coming up", de="Demnächst", fr="Prochainement", es="Próximamente")
E("birthday.turned_short", en="turned %1", de="%1 geworden", fr="a eu %1 ans", es="cumplió %1")
E("birthday.turns_short", en="turns %1", de="wird %1", fr="aura %1 ans", es="cumple %1")
E("birthday.lesson_today", en="today %1", de="heute %1", fr="aujourd’hui %1", es="hoy %1")
E("birthday.title", old="Birthdays - Qupil", en="Birthdays", fr="Anniversaires", es="Cumpleaños")
E("birthday.today_one", old="The following student has his birthday today:",
  en="This student has a birthday today:", fr="Cet élève fête son anniversaire aujourd’hui :",
  es="Este alumno cumple años hoy:")
E("birthday.today_many", old="The following students have their birthday today:",
  en="These students have a birthday today:", fr="Ces élèves fêtent leur anniversaire aujourd’hui :",
  es="Estos alumnos cumplen años hoy:")
E("birthday.last_week_one", old="The following student had his birthday last week:",
  en="This student had a birthday last week:",
  fr="Cet élève a fêté son anniversaire la semaine dernière :",
  es="Este alumno cumplió años la semana pasada:")
E("birthday.last_week_many", old="The following students had their birthday last week:",
  en="These students had a birthday last week:",
  fr="Ces élèves ont fêté leur anniversaire la semaine dernière :",
  es="Estos alumnos cumplieron años la semana pasada:")
E("birthday.none", old="In the last week no student had his birthday!",
  en="No student had a birthday in the last week.",
  fr="Aucun élève n’a fêté son anniversaire la semaine dernière.",
  es="Ningún alumno cumplió años la semana pasada.")

# ---------------------------------------------------------------- metronome / tuning
E("metronome.title", old="Metronome", en="Metronome", fr="Métronome", es="Metrónomo")
E("metronome.window_title", old="Metronome / Tuner - Qupil", en="Metronome / tuning",
  fr="Métronome / accordage", es="Metrónomo / afinación")
E("metronome.label.tempo", old="Tempo:", en="Tempo:", fr="Tempo :", es="Tempo:")
E("metronome.unit.bpm", old=" bpm", en="bpm", fr="BPM", es="ppm", c="Beats per minute, after a number.")
E("metronome.accent_every", old="Accent every", en="Accent every", fr="Accent tous les",
  es="Acento cada", c="Sentence with a number field: [Accent every] [4] [beats].")
E("metronome.beats", old="Beats", en="beats", fr="temps", es="tiempos",
  c="Sentence with a number field: [Accent every] [4] [beats].")
E("metronome.tap_hint", old="Click rhythmically on the button to set the tempo.",
  en="Tap the button in time to set the tempo.", fr="Tapez sur le bouton en rythme pour régler le tempo.",
  es="Pulse el botón al ritmo deseado para ajustar el tempo.")
E("metronome.tab.tuning", old="Tune", pick="Stimmen", en="Tuning", fr="Accordage", es="Afinación")
E("metronome.label.tuning_note", old="Tuning tone:", en="Tuning note:", fr="Note d’accord :",
  es="Nota de afinación:")
E("metronome.label.pitch", old="Tuning pitch:", en="Concert pitch:", fr="Diapason :", es="Diapasón:",
  c="Frequency of A, e.g. 442 Hz.")
E("metronome.note.a", old="A", en="A", fr="La", es="La", c="Note name of the tuning note A.")
E("metronome.note.b", en="B", de="H", fr="Si", es="Si",
  c="Note name of B natural (494 Hz at A = 440 Hz). German calls this note 'H'.")
E("metronome.note.b_flat", old="B", de="B", en="B♭", fr="Si♭", es="Si♭",
  c="Note name of B-flat (466 Hz at A = 440 Hz). German calls this note 'B'.",
  note="KORREKTUR: 1.4.1 zeigte „H“, die Tondatei klingt aber mit 466 Hz = B")
E("metronome.load_failed", old="Could not load %1", en="Could not load %1.",
  fr="Impossible de charger %1.", es="No se pudo cargar %1.", c="%1 = file name")
E("audio.init_failed", code="Konnte die Soundkarte nicht initialisieren.",
  de="Konnte die Soundkarte nicht initialisieren.", en="Could not initialize audio output.",
  fr="Impossible d’initialiser la sortie audio.", es="No se pudo inicializar la salida de audio.",
  note="In 1.4.1 hartkodiert (sdlplayer.cpp)")
E("metronome.tap", en="Tap tempo", de="Im Takt tippen", fr="Taper le tempo", es="Marcar el tempo")
E("metronome.start", en="Start", de="Start", fr="Démarrer", es="Iniciar")
E("metronome.stop", en="Stop", de="Stopp", fr="Arrêter", es="Detener")
E("metronome.slower", en="Slower", de="Langsamer", fr="Plus lent", es="Más lento")
E("metronome.faster", en="Faster", de="Schneller", fr="Plus rapide", es="Más rápido")
E("metronome.bpm_long", en="Beats per minute", de="Schläge pro Minute", fr="Battements par minute",
  es="Pulsaciones por minuto")
E("metronome.keeps_running", en="Keeps running when you switch screens.",
  de="Läuft weiter, wenn Sie die Ansicht wechseln.",
  fr="Continue de jouer quand vous changez d’écran.", es="Sigue sonando al cambiar de pantalla.")
E("metronome.play_tone", en="Play tone", de="Ton spielen", fr="Jouer la note", es="Tocar la nota")

# ---------------------------------------------------------------- documents
E("doc.viewer.title", old="Document Viewer - Qupil", en="Document preview", fr="Aperçu du document",
  es="Vista previa del documento")
E("doc.dayview.create_title", old="Create Daily Schedule - Qupil", en="Create daily overview",
  fr="Créer l’aperçu du jour", es="Crear resumen del día")
E("doc.dayview.title", old="Daily schedule", en="Daily overview", fr="Aperçu du jour",
  es="Resumen del día")
E("doc.dayview.show_last", old="Show the last", en="Show the last", fr="Afficher les",
  es="Mostrar las últimas",
  c="Sentence with a number field: [Show the last] [3] [notes for each lesson].")
E("doc.dayview.notes_per_lesson", old="notes for every lesson", en="notes for each lesson",
  fr="dernières notes de chaque cours", es="notas de cada clase",
  c="Sentence with a number field: [Show the last] [3] [notes for each lesson].")
E("doc.dayview.add_space", old="Add around", en="Add about", fr="Ajouter environ", es="Añadir unos",
  c="Sentence with a number field: [Add about] [5 cm] [of free space for handwritten notes].")
E("doc.dayview.space_for_notes", old="free space for handwritten notes",
  en="of free space for handwritten notes", fr="d’espace libre pour des notes manuscrites",
  es="de espacio libre para notas a mano",
  c="Sentence with a number field: [Add about] [5 cm] [of free space for handwritten notes].")
E("doc.share_pdf", en="Share PDF", de="PDF teilen", fr="Partager le PDF", es="Compartir PDF")

# ---------------------------------------------------------------- CSV import
E("import.csv.title", old="CSV Address Book Import - Qupil", en="Address book import (CSV)",
  fr="Import de carnet d’adresses (CSV)", es="Importación de libreta de direcciones (CSV)",
  merged=["CSV Address Book Import"])
E("import.csv.encoding", old="File Coding", en="File encoding", fr="Encodage du fichier",
  es="Codificación del archivo")
E("import.csv.assign",
  old="Please assign the database fields to the corresponding fields from your CSV-File:",
  en="Please assign the matching column of your CSV file to each database field:",
  fr="Veuillez associer à chaque champ de la base de données la colonne correspondante de votre fichier CSV :",
  es="Asigne a cada campo de la base de datos la columna correspondiente de su archivo CSV:")
E("import.csv.skip_field", old="!!!Do Not Import This Field!!!", en="– Do not import this field –",
  fr="– Ne pas importer ce champ –", es="– No importar este campo –")
E("import.csv.no_separator",
  old="Separator of the CSV file (usually comma or semicolon) could not be recognized.\nCSV import is aborted!",
  en="The separator of the CSV file (usually a comma or semicolon) could not be detected.\nThe CSV import has been canceled.",
  fr="Le séparateur du fichier CSV (généralement une virgule ou un point-virgule) n’a pas pu être détecté.\nL’import CSV est annulé.",
  es="No se pudo detectar el separador del archivo CSV (normalmente una coma o un punto y coma).\nSe ha cancelado la importación CSV.")
E("import.csv.open_failed", old="CSV file could not be opened.\nCSV import is aborted!",
  en="The CSV file could not be opened.\nThe CSV import has been canceled.",
  fr="Le fichier CSV n’a pas pu être ouvert.\nL’import CSV est annulé.",
  es="No se pudo abrir el archivo CSV.\nSe ha cancelado la importación CSV.")
E("import.csv.done",
  old="Importing the data from the CSV file was completed successfully! \n %1 entries added",
  src="The CSV import completed successfully.\n%n entry(ies) added.",
  en=["The CSV import completed successfully.\n%n entry added.",
      "The CSV import completed successfully.\n%n entries added."],
  de=["Das Importieren der Daten aus der CSV-Datei wurde erfolgreich beendet!\nEs wurde %n Eintrag hinzugefügt",
      "Das Importieren der Daten aus der CSV-Datei wurde erfolgreich beendet!\nEs wurden %n Einträge hinzugefügt"],
  fr=["L’import CSV s’est terminé avec succès.\n%n entrée ajoutée.",
      "L’import CSV s’est terminé avec succès.\n%n entrées ajoutées."],
  es=["La importación CSV ha finalizado correctamente.\nSe ha añadido %n entrada.",
      "La importación CSV ha finalizado correctamente.\nSe han añadido %n entradas."],
  note="Plural ergänzt, Tippfehler „Einräge“ → „Einträge“")
E("import.open_file", old="Open Address File - Qupil", en="Open address file",
  fr="Ouvrir un fichier d’adresses", es="Abrir archivo de direcciones")
E("import.filter_csv", old="Address CSV (*.csv)", en="Address CSV (*.csv)", fr="CSV d’adresses (*.csv)",
  es="CSV de direcciones (*.csv)", c="File dialog filter. Keep the pattern in parentheses unchanged.")

# ---------------------------------------------------------------- backup / database
E("backup.select_dir", old="Select Backup Directory", en="Select backup folder",
  fr="Choisir le dossier de sauvegarde", es="Seleccionar carpeta de copias")
E("backup.create.title", old="Create Backup - Qupil", en="Create backup", fr="Créer une sauvegarde",
  es="Crear copia de seguridad")
E("backup.create.success", old="The backup with the file name \"%1\" was successfully created!",
  en="The backup “%1” was created successfully.", fr="La sauvegarde « %1 » a été créée.",
  es="La copia de seguridad “%1” se ha creado correctamente.", c="%1 = file name")
E("backup.create.failed",
  old="The backup could not be created in the selected directory \"%1\". \nPlease check if you have write permission for this directory!",
  en="The backup could not be created in the folder “%1”.\nPlease check that you have write permission for this folder.",
  fr="La sauvegarde n’a pas pu être créée dans le dossier « %1 ».\nVérifiez que vous avez les droits d’écriture sur ce dossier.",
  es="No se pudo crear la copia de seguridad en la carpeta “%1”.\nCompruebe que tiene permiso de escritura en esa carpeta.",
  c="%1 = folder")
E("backup.open.title", old="Open Backup - Qupil", en="Open backup", fr="Ouvrir une sauvegarde",
  es="Abrir copia de seguridad")
E("backup.filter", old="Qupil Backup File (*.db)", en="Qupil backup file (*.db)",
  fr="Fichier de sauvegarde Qupil (*.db)", es="Archivo de copia de seguridad de Qupil (*.db)",
  c="File dialog filter. Keep the pattern in parentheses unchanged.")
E("backup.restore.title", old="Replay Backup - Qupil", en="Restore backup", fr="Restaurer une sauvegarde",
  es="Restaurar copia de seguridad")
E("backup.restore.warning",
  old="A backup should only be restored as data recovery after data loss. \nIf you restore a backup, changes and new entries \nthat may have been written after the backup will be deleted. \n\nWould you really like to restore the backup?",
  en="A backup should only be restored to recover from data loss.\nIf you restore a backup, any changes and new entries made after the backup will be lost.\n\nDo you really want to restore the backup?",
  fr="Une sauvegarde ne doit être restaurée qu’en cas de perte de données.\nSi vous restaurez une sauvegarde, les modifications et nouvelles entrées effectuées après la sauvegarde seront perdues.\n\nVoulez-vous vraiment restaurer la sauvegarde ?",
  es="Una copia de seguridad solo debe restaurarse para recuperar datos perdidos.\nSi restaura una copia, se perderán los cambios y las entradas nuevas posteriores a ella.\n\n¿Seguro que desea restaurar la copia de seguridad?")
E("backup.restore.success", old="The backup has been successfully restored. \nPlease restart Qupil!",
  en="The backup was restored successfully.\nPlease restart Qupil.",
  fr="La sauvegarde a été restaurée.\nVeuillez redémarrer Qupil.",
  es="La copia de seguridad se ha restaurado correctamente.\nReinicie Qupil.")
E("backup.restore.unknown_type",
  old="The backup type could not be determined! Therefore, the backup can not be restored. \nPlease contact the program author: <a href=\"mailto:fhammer@qupil.de\">fhammer@qupil.de</a> to fix this problem!",
  en="The backup type could not be determined, so the backup cannot be restored.\nPlease contact the author at %1 to fix this problem.",
  fr="Le type de sauvegarde n’a pas pu être déterminé ; la sauvegarde ne peut donc pas être restaurée.\nVeuillez contacter l’auteur à l’adresse %1 pour résoudre ce problème.",
  es="No se pudo determinar el tipo de copia, por lo que no se puede restaurar.\nPóngase en contacto con el autor en %1 para resolver el problema.",
  email=True, c="%1 = contact e-mail address", note="E-Mail-Adresse als Platzhalter, Link-HTML entfernt")
E("backup.restore.failed",
  old="The backup could not be restored! \nPlease contact the program author: <a href=\"mailto:fhammer@qupil.de\">fhammer@qupil.de</a> to fix this issue!",
  en="The backup could not be restored.\nPlease contact the author at %1 to fix this problem.",
  fr="La sauvegarde n’a pas pu être restaurée.\nVeuillez contacter l’auteur à l’adresse %1 pour résoudre ce problème.",
  es="No se pudo restaurar la copia de seguridad.\nPóngase en contacto con el autor en %1 para resolver el problema.",
  email=True, c="%1 = contact e-mail address", note="E-Mail-Adresse als Platzhalter, Link-HTML entfernt")
E("backup.restore.empty",
  old="The selected backup file does not exist or is empty. \nThe backup will not be restored!",
  en="The selected backup file does not exist or is empty.\nThe backup will not be restored.",
  fr="Le fichier de sauvegarde sélectionné n’existe pas ou est vide.\nLa sauvegarde ne sera pas restaurée.",
  es="El archivo de copia seleccionado no existe o está vacío.\nNo se restaurará la copia de seguridad.")
E("db.update_failed",
  old="An error occurred while updating the database structure. Qupil may not be able to process the data correctly. \nPlease contact the program author: <a href=\"mailto:fhammer@qupil.de\">fhammer@qupil.de</a> to fix this issue!",
  en="An error occurred while updating the database structure. Qupil may not be able to process the data correctly.\nPlease contact the author at %1 to fix this problem.",
  fr="Une erreur s’est produite lors de la mise à jour de la structure de la base de données. Qupil risque de ne pas traiter les données correctement.\nVeuillez contacter l’auteur à l’adresse %1 pour résoudre ce problème.",
  es="Se produjo un error al actualizar la estructura de la base de datos. Es posible que Qupil no procese los datos correctamente.\nPóngase en contacto con el autor en %1 para resolver el problema.",
  email=True, c="%1 = contact e-mail address", note="E-Mail-Adresse als Platzhalter, Link-HTML entfernt")
E("db.update_failed_detail",
  old="When updating the database structure from revision %0 to %1, the following error occurred:<br><b>%2</b><br>Please contact the program author: <a href=\"mailto:fhammer@qupil.de\">fhammer@qupil.de</a> to fix this problem!",
  en="While updating the database structure from revision %1 to %2, the following error occurred:\n%3\nPlease contact the author at %4 to fix this problem.",
  de="Beim Update der Datenbankstruktur von Revision %1 auf %2 ist folgender Fehler aufgetreten:\n%3\nBitte wenden Sie sich an den Programm-Autor: %4 um dieses Problem zu beheben!",
  fr="L’erreur suivante s’est produite lors de la mise à jour de la structure de la base de données de la révision %1 à %2 :\n%3\nVeuillez contacter l’auteur à l’adresse %4 pour résoudre ce problème.",
  es="Se produjo el siguiente error al actualizar la estructura de la base de datos de la revisión %1 a la %2:\n%3\nPóngase en contacto con el autor en %4 para resolver el problema.",
  c="%1, %2 = revision numbers, %3 = error text, %4 = contact e-mail address",
  note="Platzhalter %0–%2 → %1–%3 (Qt kennt kein %0), E-Mail als %4, HTML entfernt, „Author“ → „Autor“")
E("db.newer_version",
  en="This data was created with a newer version of Qupil (data version %1). Please update Qupil.",
  de="Diese Daten wurden mit einer neueren Qupil-Version erstellt (Datenversion %1). Bitte aktualisieren Sie Qupil.",
  fr="Ces données ont été créées avec une version plus récente de Qupil (version des données %1). Veuillez mettre Qupil à jour.",
  es="Estos datos se crearon con una versión más reciente de Qupil (versión de datos %1). Actualice Qupil.",
  c="%1 = data version number")
E("migration.importing", en="Importing data from Qupil 1.x…", de="Übernehme Daten aus Qupil 1.x ...",
  fr="Importation des données de Qupil 1.x…", es="Importando datos de Qupil 1.x…")
E("migration.done", en="Your data from Qupil 1.x has been imported.",
  de="Ihre Daten aus Qupil 1.x wurden übernommen.", fr="Vos données de Qupil 1.x ont été importées.",
  es="Se han importado sus datos de Qupil 1.x.")
E("migration.pre10",
  en="Data from Qupil versions before 1.0 cannot be imported directly. Please open it once with Qupil 1.4.1 first.",
  de="Daten aus Qupil-Versionen vor 1.0 können nicht direkt übernommen werden. Bitte öffnen Sie diese zuerst einmal mit Qupil 1.4.1.",
  fr="Les données des versions de Qupil antérieures à 1.0 ne peuvent pas être importées directement. Ouvrez-les d’abord une fois avec Qupil 1.4.1.",
  es="Los datos de versiones de Qupil anteriores a la 1.0 no se pueden importar directamente. Ábralos primero una vez con Qupil 1.4.1.")
E("backup.auto", en="Automatic backup", de="Automatisches Backup", fr="Sauvegarde automatique",
  es="Copia de seguridad automática")
E("backup.keep", src="Keep the last %n backup(s)",
  en=["Keep the last backup", "Keep the last %n backups"],
  de=["Nur das letzte Backup behalten", "Die letzten %n Backups behalten"],
  fr=["Conserver la dernière sauvegarde", "Conserver les %n dernières sauvegardes"],
  es=["Conservar la última copia", "Conservar las últimas %n copias"])
E("backup.password", en="Backup password (optional)", de="Backup-Passwort (optional)",
  fr="Mot de passe de la sauvegarde (facultatif)", es="Contraseña de la copia (opcional)")
E("backup.last", en="Last backup: %1", de="Letztes Backup: %1", fr="Dernière sauvegarde : %1",
  es="Última copia: %1", c="%1 = date and time")
E("backup.restore.device", en="Restore this device", de="Gerät wiederherstellen",
  fr="Restaurer cet appareil", es="Restaurar este dispositivo")
E("backup.restore.device_hint",
  en="This device gets the state of the backup and then fetches all changes from your other devices.",
  de="Dieses Gerät erhält den Stand des Backups und holt sich anschließend alle Änderungen Ihrer anderen Geräte.",
  fr="Cet appareil reprend l’état de la sauvegarde, puis récupère toutes les modifications de vos autres appareils.",
  es="Este dispositivo recupera el estado de la copia y después obtiene todos los cambios de sus otros dispositivos.")
E("backup.restore.all", en="Restore for all devices", de="Stand für alle Geräte übernehmen",
  fr="Restaurer pour tous les appareils", es="Restaurar en todos los dispositivos")
E("backup.restore.all_hint", en="Changes made after the backup are undone on all devices.",
  de="Änderungen nach dem Backup werden auf allen Geräten rückgängig gemacht.",
  fr="Les modifications postérieures à la sauvegarde sont annulées sur tous les appareils.",
  es="Los cambios posteriores a la copia se deshacen en todos los dispositivos.")

# ---------------------------------------------------------------- first start, take-over, data (new)
E("setup.welcome", en="Welcome to Qupil 2", de="Willkommen bei Qupil 2", fr="Bienvenue dans Qupil 2",
  es="Bienvenido a Qupil 2")
E("setup.question", en="How would you like to start?", de="Wie möchten Sie beginnen?",
  fr="Comment souhaitez-vous commencer ?", es="¿Cómo desea empezar?")
E("setup.legacy.title", en="Take over data from Qupil 1.x", de="Daten aus Qupil 1.x übernehmen",
  fr="Reprendre les données de Qupil 1.x", es="Importar los datos de Qupil 1.x")
E("setup.legacy.text",
  en="Students, lessons, notes, pieces, events and the sheet music library are taken over. Your Qupil 1.x data stays unchanged.",
  de="Schüler, Unterrichte, Notizen, Werke, Veranstaltungen und die Noten-Bibliothek werden übernommen. Ihre Daten in Qupil 1.x bleiben dabei unverändert.",
  fr="Les élèves, cours, notes, morceaux, événements et la bibliothèque de partitions sont repris. Vos données de Qupil 1.x restent inchangées.",
  es="Se importan alumnos, clases, notas, obras, eventos y la biblioteca de partituras. Sus datos de Qupil 1.x no se modifican.")
E("setup.legacy.found", en="Found: %1", de="Gefunden: %1", fr="Trouvé : %1", es="Encontrado: %1",
  c="%1 = folder with Qupil 1.x data, e.g. ~/.qupil")
E("setup.legacy.action", en="Take over", de="Übernehmen", fr="Reprendre", es="Importar",
  c="Button: import the data of Qupil 1.x")
E("setup.legacy.choose_folder", en="Choose folder…", de="Ordner wählen ...", fr="Choisir un dossier…",
  es="Elegir carpeta…")
E("setup.legacy.choose_file", en="Choose file…", de="Datei wählen ...", fr="Choisir un fichier…",
  es="Elegir archivo…")
E("setup.legacy.where", en="Qupil 1.x keeps its data in the folder %1.",
  de="Qupil 1.x speichert seine Daten im Ordner %1.", fr="Qupil 1.x enregistre ses données dans le dossier %1.",
  es="Qupil 1.x guarda sus datos en la carpeta %1.", c="%1 = folder, e.g. ~/.qupil or %APPDATA%\\qupil")
E("setup.legacy.mobile_hint",
  en="First copy the file “qupil.db” from the “db” folder of your Qupil 1.x data to this device, e.g. via cloud storage or the Files app.",
  de="Kopieren Sie zuerst die Datei „qupil.db“ aus dem Ordner „db“ Ihrer Qupil-1.x-Daten auf dieses Gerät, z. B. über einen Cloud-Speicher oder die Dateien-App.",
  fr="Copiez d’abord le fichier « qupil.db » du dossier « db » de vos données Qupil 1.x sur cet appareil, par exemple via un stockage en ligne ou l’app Fichiers.",
  es="Copie primero el archivo “qupil.db” de la carpeta “db” de sus datos de Qupil 1.x a este dispositivo, por ejemplo mediante un almacenamiento en la nube o la app Archivos.")
E("setup.legacy.hint_title", en="About taking over your data", de="Hinweis zur Datenübernahme",
  fr="À propos de la reprise des données", es="Acerca de la importación de datos")
E("setup.legacy.hint",
  en="Qupil 2 keeps its data in a database of its own. Your Qupil 1.x data is only read, never changed. Changes you make in Qupil 1.x afterwards are not taken over automatically – you can repeat the take-over at any time under More › Data.",
  de="Qupil 2 speichert seine Daten in einer eigenen Datenbank. Ihre Qupil-1.x-Daten werden dabei nur gelesen und nicht verändert. Änderungen, die Sie danach noch in Qupil 1.x vornehmen, werden nicht automatisch übernommen – Sie können die Übernahme jederzeit unter Mehr › Daten wiederholen.",
  fr="Qupil 2 enregistre ses données dans sa propre base de données. Vos données Qupil 1.x sont seulement lues, jamais modifiées. Les modifications faites ensuite dans Qupil 1.x ne sont pas reprises automatiquement – vous pouvez relancer la reprise à tout moment dans Plus › Données.",
  es="Qupil 2 guarda sus datos en una base de datos propia. Sus datos de Qupil 1.x solo se leen, nunca se modifican. Los cambios que haga después en Qupil 1.x no se importan automáticamente; puede repetir la importación en cualquier momento en Más › Datos.")
E("setup.backup.text", en="A backup file (.db) from Qupil 1.x or Qupil 2.",
  de="Eine Sicherungsdatei (.db) aus Qupil 1.x oder Qupil 2.",
  fr="Un fichier de sauvegarde (.db) de Qupil 1.x ou de Qupil 2.",
  es="Un archivo de copia de seguridad (.db) de Qupil 1.x o de Qupil 2.")
E("setup.backup.action", en="Choose backup…", de="Backup wählen ...", fr="Choisir une sauvegarde…",
  es="Elegir copia de seguridad…")
E("setup.fresh.title", en="Start from scratch", de="Neu beginnen", fr="Commencer à zéro",
  es="Empezar desde cero")
E("setup.fresh.text", en="Start with empty data. You can take over data later at any time under More › Data.",
  de="Mit leeren Daten starten. Eine Übernahme ist später jederzeit unter Mehr › Daten möglich.",
  fr="Commencer avec des données vides. Vous pourrez reprendre des données plus tard dans Plus › Données.",
  es="Empezar sin datos. Podrá importar datos más adelante en Más › Datos.")
E("setup.fresh.action", en="Start", de="Starten", fr="Commencer", es="Empezar")
E("setup.continue", en="Continue", de="Weiter", fr="Continuer", es="Continuar")
E("setup.error.open", en="Your data could not be opened: %1", de="Ihre Daten konnten nicht geöffnet werden: %1",
  fr="Vos données n’ont pas pu être ouvertes : %1", es="No se han podido abrir sus datos: %1",
  c="%1 = technical error message")
E("setup.error.kept",
  en="The existing file is kept in the backup folder when you restore a backup or start from scratch.",
  de="Die vorhandene Datei bleibt im Backup-Ordner erhalten, wenn Sie ein Backup zurückspielen oder neu beginnen.",
  fr="Le fichier existant est conservé dans le dossier des sauvegardes si vous restaurez une sauvegarde ou commencez à zéro.",
  es="El archivo existente se conserva en la carpeta de copias si restaura una copia de seguridad o empieza desde cero.")
E("setup.too_new.title", en="This is an older Qupil", de="Hier läuft eine ältere Qupil-Version",
  fr="Ceci est une version plus ancienne de Qupil", es="Esta es una versión anterior de Qupil")
E("setup.too_new.text",
  en="Your data has already been opened with a newer Qupil. It is all there and unchanged; this older version just cannot open it.",
  de="Ihre Daten wurden schon mit einer neueren Qupil-Version geöffnet. Sie sind vollständig und unverändert da, nur diese ältere Version kann sie nicht öffnen.",
  fr="Vos données ont déjà été ouvertes avec une version plus récente de Qupil. Elles sont complètes et intactes ; seule cette ancienne version ne peut pas les ouvrir.",
  es="Sus datos ya se abrieron con una versión más reciente de Qupil. Están completos y sin cambios; solo esta versión anterior no puede abrirlos.")
E("setup.too_new.this_copy", en="Started: Qupil %1 from %2", de="Gestartet wurde Qupil %1 aus %2",
  fr="Démarré : Qupil %1 depuis %2", es="Iniciado: Qupil %1 desde %2",
  c="%1 = version and build, %2 = folder the program was started from")
E("setup.too_new.installed", en="Installed: Qupil %1 in %2", de="Installiert ist Qupil %1 in %2",
  fr="Installé : Qupil %1 dans %2", es="Instalado: Qupil %1 en %2",
  c="%1 = version of the installed Qupil, %2 = its program file")
E("setup.too_new.start_installed", en="Start the installed Qupil", de="Installiertes Qupil starten",
  fr="Démarrer le Qupil installé", es="Iniciar el Qupil instalado")
E("setup.too_new.desktop_hint",
  en="You probably started it from an old shortcut or an old folder. Please start Qupil from the start menu or your usual launcher, or download the latest version.",
  de="Vermutlich wurde es über eine alte Verknüpfung oder einen alten Ordner gestartet. Bitte starten Sie Qupil über das Startmenü bzw. Ihren gewohnten Starter oder laden Sie die neueste Version herunter.",
  fr="Il a probablement été démarré depuis un ancien raccourci ou un ancien dossier. Veuillez démarrer Qupil depuis le menu Démarrer ou votre lanceur habituel, ou télécharger la dernière version.",
  es="Probablemente se inició desde un acceso directo o una carpeta antiguos. Inicie Qupil desde el menú Inicio o su lanzador habitual, o descargue la versión más reciente.")
E("setup.too_new.cleanup",
  en="You can then delete the old shortcut and the old folder; your data is not stored there.",
  de="Die alte Verknüpfung und den alten Ordner können Sie danach löschen, Ihre Daten liegen nicht darin.",
  fr="Vous pourrez ensuite supprimer l’ancien raccourci et l’ancien dossier ; vos données n’y sont pas.",
  es="Después puede borrar el acceso directo y la carpeta antiguos; sus datos no están ahí.")
E("setup.too_new.download", en="Download the latest version", de="Neueste Version herunterladen",
  fr="Télécharger la dernière version", es="Descargar la versión más reciente")
E("setup.too_new.mobile_hint",
  en="Please update Qupil (TestFlight, App Store or the latest Android file). Afterwards your data opens as usual.",
  de="Bitte aktualisieren Sie Qupil (TestFlight, App Store oder die neueste Android-Datei). Danach öffnen sich Ihre Daten wie gewohnt.",
  fr="Veuillez mettre Qupil à jour (TestFlight, App Store ou le dernier fichier Android). Vos données s’ouvriront ensuite comme d’habitude.",
  es="Actualice Qupil (TestFlight, App Store o el archivo de Android más reciente). Después sus datos se abrirán como siempre.")
E("setup.too_new.other_choices", en="Show other options", de="Andere Möglichkeiten anzeigen",
  fr="Afficher les autres possibilités", es="Mostrar otras opciones")
E("setup.error.no_data", en="No Qupil 1.x data was found in “%1”.",
  de="In „%1“ wurden keine Qupil-1.x-Daten gefunden.", fr="Aucune donnée Qupil 1.x n’a été trouvée dans « %1 ».",
  es="No se han encontrado datos de Qupil 1.x en “%1”.", c="%1 = folder")
E("setup.error.read", en="“%1” could not be read. %2", de="„%1“ konnte nicht gelesen werden. %2",
  fr="Impossible de lire « %1 ». %2", es="No se ha podido leer “%1”. %2",
  c="%1 = file, %2 = technical reason (may be empty)")
E("setup.error.unknown", en="“%1” contains neither Qupil 1.x data nor a Qupil backup.",
  de="„%1“ enthält weder Qupil-1.x-Daten noch ein Qupil-Backup.",
  fr="« %1 » ne contient ni des données Qupil 1.x ni une sauvegarde Qupil.",
  es="“%1” no contiene datos de Qupil 1.x ni una copia de seguridad de Qupil.", c="%1 = file")
E("setup.error.failed", en="The data could not be taken over: %1",
  de="Die Daten konnten nicht übernommen werden: %1", fr="Les données n’ont pas pu être reprises : %1",
  es="No se han podido importar los datos: %1", c="%1 = technical error message")
E("takeover.failed", en="Take-over failed", de="Übernahme fehlgeschlagen", fr="Échec de la reprise",
  es="Error en la importación")
E("summary.title.legacy", en="Take-over complete", de="Übernahme abgeschlossen", fr="Reprise terminée",
  es="Importación completada")
E("summary.title.backup", en="Backup restored", de="Backup zurückgespielt", fr="Sauvegarde restaurée",
  es="Copia de seguridad restaurada")
E("summary.check_hint", en="Please check your data briefly – then off you go.",
  de="Bitte werfen Sie einen kurzen Blick auf Ihre Daten – dann kann es losgehen.",
  fr="Jetez un rapide coup d’œil à vos données – et c’est parti.",
  es="Revise brevemente sus datos y listo para empezar.")
E("summary.source", en="From: %1", de="Aus: %1", fr="Source : %1", es="Origen: %1", c="%1 = folder or file")
E("summary.settings", en="Lists and settings (styles, locations, instruments) were taken over as well.",
  de="Listen und Einstellungen (Stilrichtungen, Unterrichtsorte, Instrumente) wurden ebenfalls übernommen.",
  fr="Les listes et paramètres (styles, lieux, instruments) ont également été repris.",
  es="También se han importado las listas y los ajustes (estilos, lugares, instrumentos).")
E("summary.step.lessons", en="Lessons", de="Unterrichte", fr="Cours", es="Clases",
  c="Progress step while importing")
E("summary.students", src="%n student(s)", en=["%n student", "%n students"],
  de=["%n Schüler", "%n Schüler"], fr=["%n élève", "%n élèves"], es=["%n alumno", "%n alumnos"])
E("summary.archived_students", src="%n archived student(s)",
  en=["%n archived student", "%n archived students"],
  de=["%n archivierter Schüler", "%n archivierte Schüler"],
  fr=["%n élève archivé", "%n élèves archivés"], es=["%n alumno archivado", "%n alumnos archivados"])
E("summary.lessons", src="%n lesson(s)", en=["%n lesson", "%n lessons"],
  de=["%n Unterricht", "%n Unterrichte"], fr=["%n cours", "%n cours"], es=["%n clase", "%n clases"])
E("summary.notes", src="%n note(s)", en=["%n note", "%n notes"], de=["%n Notiz", "%n Notizen"],
  fr=["%n note", "%n notes"], es=["%n nota", "%n notas"])
E("summary.pieces", src="%n piece(s)", en=["%n piece", "%n pieces"], de=["%n Werk", "%n Werke"],
  fr=["%n morceau", "%n morceaux"], es=["%n obra", "%n obras"])
E("summary.activities", src="%n activity/activities", en=["%n activity", "%n activities"],
  de=["%n Aktivität", "%n Aktivitäten"], fr=["%n activité", "%n activités"],
  es=["%n actividad", "%n actividades"])
E("summary.events", src="%n event(s)", en=["%n event", "%n events"],
  de=["%n Veranstaltung", "%n Veranstaltungen"], fr=["%n événement", "%n événements"],
  es=["%n evento", "%n eventos"])
E("summary.archived_events", src="%n archived event(s)", en=["%n archived event", "%n archived events"],
  de=["%n archivierte Veranstaltung", "%n archivierte Veranstaltungen"],
  fr=["%n événement archivé", "%n événements archivés"], es=["%n evento archivado", "%n eventos archivados"])
E("summary.library", src="%n item(s) in the sheet music library",
  en=["%n item in the sheet music library", "%n items in the sheet music library"],
  de=["%n Eintrag in der Noten-Bibliothek", "%n Einträge in der Noten-Bibliothek"],
  fr=["%n partition dans la bibliothèque", "%n partitions dans la bibliothèque"],
  es=["%n partitura en la biblioteca", "%n partituras en la biblioteca"])
E("summary.reminders", src="%n reminder(s)", en=["%n reminder", "%n reminders"],
  de=["%n Erinnerung", "%n Erinnerungen"], fr=["%n rappel", "%n rappels"],
  es=["%n recordatorio", "%n recordatorios"])
E("summary.instruments", src="%n instrument(s)", en=["%n instrument", "%n instruments"],
  de=["%n Instrument", "%n Instrumente"], fr=["%n instrument", "%n instruments"],
  es=["%n instrumento", "%n instrumentos"])
E("summary.skipped", src="%n leftover(s) of deleted students not taken over (%1)",
  en=["%n leftover of deleted students or lesson assignments was not taken over (%1). Qupil 1.x no longer showed it either.",
      "%n leftovers of deleted students or lesson assignments were not taken over (%1). Qupil 1.x no longer showed them either."],
  de=["%n Rest gelöschter Schüler oder Unterrichtszuordnungen wurde nicht übernommen (%1). Qupil 1.x zeigte ihn auch nicht mehr an.",
      "%n Reste gelöschter Schüler oder Unterrichtszuordnungen wurden nicht übernommen (%1). Qupil 1.x zeigte sie auch nicht mehr an."],
  fr=["%n reste d’élèves ou d’inscriptions à des cours supprimés n’a pas été repris (%1). Qupil 1.x ne l’affichait plus non plus.",
      "%n restes d’élèves ou d’inscriptions à des cours supprimés n’ont pas été repris (%1). Qupil 1.x ne les affichait plus non plus."],
  es=["No se ha transferido %n resto de alumnos o asignaciones a clases eliminados (%1). Qupil 1.x tampoco lo mostraba ya.",
      "No se han transferido %n restos de alumnos o asignaciones a clases eliminados (%1). Qupil 1.x tampoco los mostraba ya."],
  c="Records that Qupil 1.x kept in its database after a student was deleted or removed from a lesson, "
    "but no longer showed. %1 = what they were, e.g. “250 activities, 40 programme items, 10 notes”")
E("summary.programme_items", src="%n programme item(s)", en=["%n programme item", "%n programme items"],
  de=["%n Programmpunkt", "%n Programmpunkte"], fr=["%n numéro de programme", "%n numéros de programme"],
  es=["%n punto del programa", "%n puntos del programa"],
  c="Pieces in the programme of a recital")
E("summary.lesson_assignments", src="%n lesson assignment(s)", en=["%n lesson assignment", "%n lesson assignments"],
  de=["%n Unterrichtszuordnung", "%n Unterrichtszuordnungen"], fr=["%n inscription à un cours", "%n inscriptions à des cours"],
  es=["%n asignación a una clase", "%n asignaciones a clases"],
  c="A student assigned to a lesson")
E("summary.unparsed_dates", src="%n date(s) in an unknown format kept as text",
  en=["%n date had an unknown format and was kept as text.",
      "%n dates had an unknown format and were kept as text."],
  de=["%n Datum hatte ein unbekanntes Format und wurde als Text übernommen.",
      "%n Datumsangaben hatten ein unbekanntes Format und wurden als Text übernommen."],
  fr=["%n date avait un format inconnu et a été conservée comme texte.",
      "%n dates avaient un format inconnu et ont été conservées comme texte."],
  es=["%n fecha tenía un formato desconocido y se ha conservado como texto.",
      "%n fechas tenían un formato desconocido y se han conservado como texto."])
E("data.replace_warning",
  en="The data currently in Qupil 2 will be replaced by the data taken over.",
  de="Die aktuellen Daten in Qupil 2 werden durch die übernommenen Daten ersetzt.",
  fr="Les données actuelles de Qupil 2 seront remplacées par les données reprises.",
  es="Los datos actuales de Qupil 2 se sustituirán por los datos importados.")
E("data.safety_backup", en="Your current data is backed up automatically beforehand.",
  de="Ihre aktuellen Daten werden vorher automatisch gesichert.",
  fr="Vos données actuelles sont sauvegardées automatiquement au préalable.",
  es="Antes se hace automáticamente una copia de seguridad de sus datos actuales.")
E("data.imported_at", en="Taken over from Qupil 1.x on %1", de="Aus Qupil 1.x übernommen am %1",
  fr="Repris de Qupil 1.x le %1", es="Importado de Qupil 1.x el %1", c="%1 = date and time")
E("data.restored_at", en="Restored from a backup on %1", de="Aus einem Backup zurückgespielt am %1",
  fr="Restauré à partir d’une sauvegarde le %1", es="Restaurado desde una copia de seguridad el %1",
  c="%1 = date and time")
E("data.last_auto_backup", en="Last automatic backup: %1", de="Letztes automatisches Backup: %1",
  fr="Dernière sauvegarde automatique : %1", es="Última copia automática: %1", c="%1 = date and time")
E("data.auto_backup_info", en="Qupil makes an automatic backup once a day and keeps the last 14.",
  de="Qupil erstellt einmal täglich ein automatisches Backup und behält die letzten 14.",
  fr="Qupil effectue une sauvegarde automatique par jour et conserve les 14 dernières.",
  es="Qupil hace una copia automática al día y conserva las 14 últimas.")
E("data.location", en="Stored in %1", de="Gespeichert in %1", fr="Enregistré dans %1", es="Guardado en %1",
  c="%1 = path of the database file")
E("data.backup_now", en="Create backup…", de="Backup erstellen ...", fr="Créer une sauvegarde…",
  es="Crear copia de seguridad…")
E("data.restore", en="Restore backup…", de="Backup zurückspielen ...", fr="Restaurer une sauvegarde…",
  es="Restaurar copia de seguridad…")
E("data.take_over", en="Take over from Qupil 1.x…", de="Aus Qupil 1.x übernehmen ...",
  fr="Reprendre de Qupil 1.x…", es="Importar de Qupil 1.x…")
E("data.open_backup_folder", en="Open backup folder", de="Backup-Ordner öffnen",
  fr="Ouvrir le dossier des sauvegardes", es="Abrir carpeta de copias")
E("data.reset", en="Reset Qupil on this device", de="Qupil auf diesem Gerät zurücksetzen",
  fr="Réinitialiser Qupil sur cet appareil", es="Restablecer Qupil en este dispositivo",
  c="Settings › Data and backups, last row: everything on this device as if newly installed")
E("reset.title", en="Reset Qupil?", de="Qupil zurücksetzen?", fr="Réinitialiser Qupil ?", es="¿Restablecer Qupil?")
E("reset.text",
  en="Afterwards Qupil on this device is as if newly installed. Deleted here: all students, lessons, notes and events, "
     "the Nextcloud login and the Wi-Fi pairings. Appearance, language and sounds stay.\n\n"
     "Qupil first makes a backup that you can restore right afterwards. Nothing changes on your other devices "
     "or in the Nextcloud.",
  de="Qupil ist danach auf diesem Gerät wie neu installiert. Gelöscht werden hier alle Schüler, Unterrichte, Notizen "
     "und Veranstaltungen, die Anmeldung bei der Nextcloud und die WLAN-Kopplungen. Darstellung, Sprache und Klänge "
     "bleiben.\n\nVorher legt Qupil ein Backup an, das Sie gleich danach wiederherstellen können. Auf Ihren anderen "
     "Geräten und in der Nextcloud ändert sich nichts.",
  fr="Ensuite, Qupil sera sur cet appareil comme fraîchement installé. Supprimés ici : tous les élèves, cours, notes "
     "et événements, la connexion à Nextcloud et les associations Wi-Fi. L’apparence, la langue et les sons sont "
     "conservés.\n\nQupil crée d’abord une sauvegarde que vous pourrez restaurer juste après. Rien ne change sur vos "
     "autres appareils ni dans Nextcloud.",
  es="Después, Qupil quedará en este dispositivo como recién instalado. Se eliminan aquí todos los alumnos, clases, "
     "notas y eventos, el inicio de sesión en Nextcloud y las vinculaciones por Wi-Fi. El aspecto, el idioma y los "
     "sonidos se mantienen.\n\nAntes, Qupil hace una copia de seguridad que podrá restaurar justo después. En sus "
     "otros dispositivos y en Nextcloud no cambia nada.",
  c="Confirmation before resetting Qupil on this device")
E("reset.accept", en="Reset", de="Zurücksetzen", fr="Réinitialiser", es="Restablecer",
  c="Button in the confirmation: resets Qupil on this device")
E("reset.busy", en="A sync is running. Please try again in a moment.",
  de="Gerade wird synchronisiert. Bitte versuchen Sie es gleich noch einmal.",
  fr="Une synchronisation est en cours. Veuillez réessayer dans un instant.",
  es="Se está sincronizando. Vuelva a intentarlo en un momento.",
  c="Short message: resetting is not possible while a sync runs")
E("reset.failed.title", en="Not reset", de="Nicht zurückgesetzt", fr="Pas réinitialisé", es="No restablecido")
E("reset.failed", en="Qupil could not make a backup, so nothing was deleted.\n\n%1",
  de="Qupil konnte kein Backup anlegen und hat deshalb nichts gelöscht.\n\n%1",
  fr="Qupil n’a pas pu créer de sauvegarde, rien n’a donc été supprimé.\n\n%1",
  es="Qupil no pudo hacer una copia de seguridad, así que no se ha eliminado nada.\n\n%1",
  c="%1 = technical error message")
E("setup.reset_backup.title", en="Data from before the reset", de="Daten von vor dem Zurücksetzen",
  fr="Données d’avant la réinitialisation", es="Datos de antes del restablecimiento",
  c="Setup screen right after a reset: the backup made just before it")
E("setup.reset_backup.text", en="Qupil backed them up on %1. Set up the Nextcloud and Wi-Fi again afterwards.",
  de="Qupil hat sie am %1 gesichert. Nextcloud und WLAN richten Sie danach neu ein.",
  fr="Qupil les a sauvegardées le %1. Configurez ensuite à nouveau Nextcloud et le Wi-Fi.",
  es="Qupil los guardó el %1. Después, vuelva a configurar Nextcloud y el Wi-Fi.",
  c="%1 = date and time of the backup")
E("setup.reset_backup.action", en="Restore", de="Wiederherstellen", fr="Restaurer", es="Restaurar",
  c="Setup screen after a reset: restores the backup made just before it")
E("setup.demo.action", en="Try it out with sample data", de="Mit Beispieldaten ausprobieren",
  fr="Essayer avec des données d’exemple", es="Probar con datos de ejemplo")
E("summary.title.demo", en="Sample data loaded", de="Beispieldaten geladen", fr="Données d’exemple chargées",
  es="Datos de ejemplo cargados")
E("summary.demo_done", en="Invented students, lessons and events to try everything out.",
  de="Erfundene Schüler, Unterrichte und Veranstaltungen zum Ausprobieren.",
  fr="Des élèves, cours et événements fictifs pour tout essayer.",
  es="Alumnos, clases y eventos inventados para probarlo todo.")
E("data.demo",
  en="You are working with sample data. Take over your own data whenever you like – it replaces the sample data.",
  de="Sie arbeiten mit Beispieldaten. Übernehmen Sie Ihre eigenen Daten, wann immer Sie möchten – sie ersetzen die Beispieldaten.",
  fr="Vous travaillez avec des données d’exemple. Reprenez vos propres données quand vous le souhaitez – elles remplacent les données d’exemple.",
  es="Está trabajando con datos de ejemplo. Importe sus propios datos cuando quiera: sustituyen a los datos de ejemplo.")
E("backup.restore.action", en="Restore", de="Zurückspielen", fr="Restaurer", es="Restaurar")
E("common.filter_all", en="All files (*)", de="Alle Dateien (*)", fr="Tous les fichiers (*)",
  es="Todos los archivos (*)", c="File dialog filter. Keep the pattern in parentheses unchanged.")

# ---------------------------------------------------------------- screens of Qupil 2 (new)
E("common.saved", en="Saved", de="Gespeichert", fr="Enregistré", es="Guardado")
E("time.today", en="Today", de="Heute", fr="Aujourd’hui", es="Hoy")
E("time.yesterday", en="Yesterday", de="Gestern", fr="Hier", es="Ayer")
E("time.days_ago", src="%n day(s) ago", en=["%n day ago", "%n days ago"], de=["vor %n Tag", "vor %n Tagen"],
  fr=["il y a %n jour", "il y a %n jours"], es=["hace %n día", "hace %n días"])
E("time.weeks_ago", src="%n week(s) ago", en=["%n week ago", "%n weeks ago"], de=["vor %n Woche", "vor %n Wochen"],
  fr=["il y a %n semaine", "il y a %n semaines"], es=["hace %n semana", "hace %n semanas"])
E("time.in_days", src="in %n day(s)", en=["in %n day", "in %n days"], de=["in %n Tag", "in %n Tagen"],
  fr=["dans %n jour", "dans %n jours"], es=["en %n día", "en %n días"])
E("calendar.previous_month", en="Previous month", de="Vorheriger Monat", fr="Mois précédent", es="Mes anterior")
E("calendar.next_month", en="Next month", de="Nächster Monat", fr="Mois suivant", es="Mes siguiente")
E("calendar.previous_year", en="Previous year", de="Vorheriges Jahr", fr="Année précédente", es="Año anterior")
E("calendar.next_year", en="Next year", de="Nächstes Jahr", fr="Année suivante", es="Año siguiente")
E("calendar.clear", en="No date", de="Kein Datum", fr="Aucune date", es="Sin fecha")
E("today.birthday_on", en="Birthday on %1", de="Geburtstag am %1", fr="Anniversaire le %1", es="Cumpleaños el %1",
  c="%1 = weekday and date")
E("today.reminder", en="Reminder", de="Erinnerung", fr="Rappel", es="Recordatorio")
E("today.running", en="Now", de="Läuft", fr="En cours", es="En curso", c="Badge on the lesson that is running now")
E("today.pieces_in_progress", src="%n piece(s) in progress", en=["%n piece in progress", "%n pieces in progress"],
  de=["%n Werk in Arbeit", "%n Werke in Arbeit"], fr=["%n morceau en cours", "%n morceaux en cours"],
  es=["%n obra en curso", "%n obras en curso"])
E("today.pieces_ready", src="%n ready to perform", en=["%n ready to perform", "%n ready to perform"],
  de=["%n vorspielreif", "%n vorspielreif"], fr=["%n prêt à jouer", "%n prêts à jouer"],
  es=["%n lista para tocar", "%n listas para tocar"])
E("schedule.new_student", en="New student", de="Neuer Schüler", fr="Nouvel élève", es="Nuevo alumno")
E("schedule.new_lesson", en="New lesson", de="Neuer Unterricht", fr="Nouveau cours", es="Nueva clase")
E("schedule.day_lessons", en="Lessons", de="Unterricht", fr="Cours", es="Clases")
E("schedule.no_lessons_day", en="No lessons on this day", de="An diesem Tag kein Unterricht",
  fr="Pas de cours ce jour-là", es="No hay clases este día")
E("schedule.pick_hint", en="Choose a lesson or a student.", de="Wählen Sie einen Unterricht oder einen Schüler.",
  fr="Choisissez un cours ou un élève.", es="Elija una clase o un alumno.")
E("students.pick_hint", en="Choose a student.", de="Wählen Sie einen Schüler.", fr="Choisissez un élève.",
  es="Elija un alumno.")
E("students.empty", en="No students yet. Add one with +.", de="Noch keine Schüler. Mit + legen Sie einen an.",
  fr="Aucun élève pour l’instant. Ajoutez-en un avec +.", es="Todavía no hay alumnos. Añada uno con +.")
E("students.no_match", en="No student matches the search.", de="Kein Schüler passt zur Suche.",
  fr="Aucun élève ne correspond à la recherche.", es="Ningún alumno coincide con la búsqueda.")
E("students.no_lesson_short", en="no lesson", de="kein Unterricht", fr="aucun cours", es="sin clase")
E("student.inactive_lessons", src="+%n inactive", en=["+%n inactive", "+%n inactive"], de=["+%n inaktiv", "+%n inaktiv"],
  fr=["+%n inactif", "+%n inactifs"], es=["+%n inactiva", "+%n inactivas"], c="Earlier lessons of a student")
E("student.no_lesson", en="This student is not in any lesson yet. Add the student to a lesson to write notes and pieces.",
  de="Dieser Schüler ist noch in keinem Unterricht. Fügen Sie ihn einem Unterricht hinzu, um Notizen und Werke anzulegen.",
  fr="Cet élève ne participe encore à aucun cours. Ajoutez-le à un cours pour saisir des notes et des morceaux.",
  es="Este alumno aún no está en ninguna clase. Añádalo a una clase para escribir notas y obras.")
E("student.new_hint", en="Everything else (address, parents, rental instrument) is under “Data” on the student’s page.",
  de="Alles Weitere (Adresse, Eltern, Leihinstrument) finden Sie beim Schüler unter „Daten“.",
  fr="Le reste (adresse, parents, instrument loué) se trouve dans « Données » sur la page de l’élève.",
  es="Todo lo demás (dirección, padres, instrumento prestado) está en «Datos» en la página del alumno.")
E("student.add_reminder", en="Set up reminder…", de="Erinnerung einrichten ...", fr="Créer un rappel…",
  es="Crear recordatorio…")
E("notes.empty", en="No notes yet.", de="Noch keine Notizen.", fr="Aucune note pour l’instant.",
  es="Todavía no hay notas.")
E("note.new_from", en="New note from this (today)", de="Neue Notiz daraus (heute)", fr="Nouvelle note à partir de celle-ci (aujourd’hui)",
  es="Nueva nota a partir de esta (hoy)", c="Menu of a note: a new note for today that starts with this note's text")
E("plan.from_tasks.source", en="From the tasks of %1", de="Aus den Aufgaben vom %1", fr="Des devoirs du %1",
  es="De las tareas del %1", c="%1 = date with weekday")
E("task.delete.title", en="Delete tasks", de="Aufgaben löschen", fr="Supprimer les devoirs", es="Eliminar tareas")
E("task.delete.confirm", en="The tasks of %1 will be deleted, in the student's app as well.",
  de="Die Aufgaben vom %1 werden gelöscht, auch in der App des Schülers.",
  fr="Les devoirs du %1 seront supprimés, aussi dans l’application de l’élève.",
  es="Se eliminarán las tareas del %1, también en la aplicación del alumno.", c="%1 = date of the lesson")
E("task.delete.private", en="The private note of this lesson goes with them.",
  de="Die private Notiz dieser Stunde wird mit gelöscht.", fr="La note privée de ce cours est supprimée avec eux.",
  es="La nota privada de esta clase se elimina con ellas.")
E("note.edit", en="Edit note", de="Notiz bearbeiten", fr="Modifier la note", es="Editar nota")
E("note.changed_elsewhere", en="This note was changed or deleted on another device meanwhile. Nothing was saved: please open it again.",
  de="Diese Notiz wurde inzwischen auf einem anderen Gerät geändert oder gelöscht. Es wurde nichts gespeichert: bitte neu öffnen.",
  fr="Cette note a été modifiée ou supprimée entre-temps sur un autre appareil. Rien n’a été enregistré : veuillez la rouvrir.",
  es="Esta nota se modificó o se eliminó entretanto en otro dispositivo. No se guardó nada: vuelve a abrirla.")
E("plan.changed_elsewhere", en="This plan was changed, finished or deleted on another device meanwhile. Nothing was saved: please open it again.",
  de="Diese Planung wurde inzwischen auf einem anderen Gerät geändert, abgeschlossen oder gelöscht. Es wurde nichts gespeichert: bitte neu öffnen.",
  fr="Cette planification a été modifiée, terminée ou supprimée entre-temps sur un autre appareil. Rien n’a été enregistré : veuillez la rouvrir.",
  es="Esta planificación se modificó, terminó o eliminó entretanto en otro dispositivo. No se guardó nada: vuelve a abrirla.")
E("note.copy_private", en="Another student's copy of this note has text “Only for me” that this window does not show. Nothing was saved: please save it for this student only.",
  de="Die Kopie dieser Notiz bei einem anderen Schüler hat Text „Nur für mich“, den dieses Fenster nicht zeigt. Es wurde nichts gespeichert: bitte nur für diesen Schüler speichern.",
  fr="La copie de cette note chez un autre élève contient du texte « Pour moi seul » que cette fenêtre n’affiche pas. Rien n’a été enregistré : enregistrez-la seulement pour cet élève.",
  es="La copia de esta nota de otro alumno tiene texto «Solo para mí» que esta ventana no muestra. No se guardó nada: guárdala solo para este alumno.")
E("plan.copy_private", en="Another student's copy of this plan has text “Only for me” that is not shown here. Nothing was saved: please save it for this student only.",
  de="Die Kopie dieser Planung bei einem anderen Schüler hat Text „Nur für mich“, der hier nicht zu sehen ist. Es wurde nichts gespeichert: bitte nur für diesen Schüler speichern.",
  fr="La copie de cette planification chez un autre élève contient du texte « Pour moi seul » qui n’est pas affiché ici. Rien n’a été enregistré : enregistrez-la seulement pour cet élève.",
  es="La copia de esta planificación de otro alumno tiene texto «Solo para mí» que no se muestra aquí. No se guardó nada: guárdala solo para este alumno.")
E("note.share.unavailable", en="This note is now only for you or deleted: it is not shared.",
  de="Diese Notiz ist inzwischen „Nur für mich“ oder gelöscht und wird nicht geteilt.",
  fr="Cette note est désormais réservée à vous ou supprimée : elle n’est pas partagée.",
  es="Esta nota ahora es solo para ti o se ha eliminado: no se comparte.")
E("note.share", en="Share as a message", de="Als Nachricht teilen", fr="Partager comme message",
  es="Compartir como mensaje", c="Sends the note to the student through the system's share menu (Messages, WhatsApp …)")
E("note.share.heading", en="Homework from %1", de="Hausaufgaben vom %1", fr="Devoirs du %1", es="Tareas del %1",
  c="First line of a shared note; %1 is the date with weekday")
E("note.share.copied", en="Copied – paste it into a message", de="Kopiert – zum Einfügen in eine Nachricht",
  fr="Copié – à coller dans un message", es="Copiado: pégalo en un mensaje",
  c="Toast on desktop systems, which have no share menu")
E("pieces.empty", en="No pieces yet.", de="Noch keine Werke.", fr="Aucun morceau pour l’instant.",
  es="Todavía no hay obras.")
E("piece.edit", en="Edit piece", de="Werk bearbeiten", fr="Modifier le morceau", es="Editar obra")
E("loans.empty", en="No borrowed sheet music.", de="Keine ausgeliehenen Noten.", fr="Aucune partition empruntée.",
  es="No hay partituras prestadas.")
E("lesson.edit", en="Edit lesson", de="Unterricht bearbeiten", fr="Modifier le cours", es="Editar clase")
E("student.edit_data", en="Edit student", de="Schülerdaten bearbeiten", fr="Modifier l’élève", es="Editar alumno")
E("lesson.duration", en="%1 minutes", de="%1 Minuten", fr="%1 minutes", es="%1 minutos", c="%1 = lesson length")
E("lesson.name.auto_short", en="Automatic", de="Automatisch", fr="Automatique", es="Automático")
E("lesson.name.manual_short", en="Own name", de="Eigener Name", fr="Nom libre", es="Nombre propio")
E("lesson.name.required", en="Without a name the lesson cannot be saved. Please enter one or choose “Automatic”.",
  de="Ohne Namen lässt sich der Unterricht nicht speichern. Bitte geben Sie einen Namen ein oder wählen Sie „Automatisch“.",
  fr="Sans nom, le cours ne peut pas être enregistré. Veuillez saisir un nom ou choisir « Automatique ».",
  es="Sin nombre, la clase no se puede guardar. Introduzca un nombre o elija «Automático».",
  c="Under the empty “Own name” field of a lesson; “Automatic” is lesson.name.auto_short")
E("together.and", en="%1 and %2", de="%1 und %2", fr="%1 et %2", es="%1 y %2",
  c="End of a list; %1 = all but the last item (joined with a comma), %2 = the last item")
E("together.label", en="%1 · together", de="%1 · gemeinsam", fr="%1 · regroupés", es="%1 · juntas",
  c="Under the lesson name when a student's individual lessons are kept together; %1 = days and times, e.g. Mo 15:00 and Th 16:30")
E("together.offer_title_two", en="Two individual lessons a week", de="Zweimal Einzelunterricht pro Woche",
  fr="Deux cours individuels par semaine", es="Dos clases individuales por semana",
  c="Offer on the student's page when a student has individual lessons on two days")
E("together.offer_title_more", en="%1 individual lessons a week", de="%1-mal Einzelunterricht pro Woche",
  fr="%1 cours individuels par semaine", es="%1 clases individuales por semana", c="%1 = number of lessons (3 or more)")
E("together.offer_text_two", en="%1 has individual lessons on %2. Should both lessons show the same notes, plans and pieces?",
  de="%1 hat Einzelunterricht am %2. Sollen beide Stunden dieselben Notizen, Planungen und Werke zeigen?",
  fr="%1 a des cours individuels le %2. Les deux cours doivent-ils afficher les mêmes notes, préparations et morceaux ?",
  es="%1 tiene clases individuales el %2. ¿Deben ambas clases mostrar las mismas notas, planificaciones y obras?",
  c="%1 = first name, %2 = the days, e.g. Monday and Thursday")
E("together.offer_text_more", en="%1 has individual lessons on %2. Should all lessons show the same notes, plans and pieces?",
  de="%1 hat Einzelunterricht am %2. Sollen alle Stunden dieselben Notizen, Planungen und Werke zeigen?",
  fr="%1 a des cours individuels le %2. Tous les cours doivent-ils afficher les mêmes notes, préparations et morceaux ?",
  es="%1 tiene clases individuales el %2. ¿Deben todas las clases mostrar las mismas notas, planificaciones y obras?",
  c="%1 = first name, %2 = the days, e.g. Monday, Wednesday and Friday")
E("together.keep", en="Keep together", de="Gemeinsam führen", fr="Regrouper", es="Llevar juntas",
  c="Button: the student's individual lessons share notes, plans and pieces")
E("together.separate", en="Keep separate", de="Getrennt lassen", fr="Laisser séparés", es="Dejar separadas",
  c="Button: the offer to keep the lessons together does not come again")
E("together.switch_two", en="Keep both lessons together", de="Beide Stunden gemeinsam führen",
  fr="Regrouper les deux cours", es="Llevar ambas clases juntas", c="Switch in the lesson menu of the student's page")
E("together.switch_more", en="Keep all lessons together", de="Alle Stunden gemeinsam führen",
  fr="Regrouper tous les cours", es="Llevar todas las clases juntas", c="Switch in the lesson menu (3 or more lessons)")
E("together.switch_hint", en="%1 show the same notes, plans and pieces.", de="%1 zeigen dieselben Notizen, Planungen und Werke.",
  fr="%1 affichent les mêmes notes, préparations et morceaux.", es="%1 muestran las mismas notas, planificaciones y obras.",
  c="%1 = the days, e.g. Monday and Thursday")
E("together.with", en="Keep together with %1", de="Gemeinsam mit %1 führen", fr="Regrouper avec le %1", es="Llevar junto con el %1",
  c="Switch in the lesson editor; %1 = weekday of the student's other individual lesson, e.g. Monday")
E("together.with_hint", en="%1 already has an individual lesson on %2 at %3. Both lessons then show the same notes, plans and pieces.",
  de="%1 hat schon Einzelunterricht am %2 um %3. Beide Stunden zeigen dann dieselben Notizen, Planungen und Werke.",
  fr="%1 a déjà un cours individuel le %2 à %3. Les deux cours affichent alors les mêmes notes, préparations et morceaux.",
  es="%1 ya tiene clase individual el %2 a las %3. Ambas clases mostrarán entonces las mismas notas, planificaciones y obras.",
  c="%1 = first name, %2 = weekday, %3 = time of the other lesson")
E("lesson.no_students", en="No students in this lesson yet.", de="Noch keine Schüler in diesem Unterricht.",
  fr="Aucun élève dans ce cours pour l’instant.", es="Todavía no hay alumnos en esta clase.")
E("lesson.last_note_all", en="Last note · for everybody", de="Letzte Notiz · für alle", fr="Dernière note · pour tous",
  es="Última nota · para todos", c="Group or ensemble: the same note for all, shown once")
E("lesson.for_all", en="%1 · for everybody: %2", de="%1 · für alle: %2", fr="%1 · pour tous : %2", es="%1 · para todos: %2",
  c="Running lesson of a group; %1 = date, %2 = the note")
E("plan.planned_today_all", en="Planned for today · for everybody", de="Geplant für heute · für alle",
  fr="Prévu pour aujourd’hui · pour tous", es="Planificado para hoy · para todos")
E("plan.planned_for_all", en="Planned for %1 · for everybody", de="Geplant für %1 · für alle",
  fr="Prévu pour le %1 · pour tous", es="Planificado para el %1 · para todos",
  c="Above a group's plan for a coming lesson (not today's); %1 = weekday and date")
E("lesson.note_for_all", en="Note for everybody", de="Notiz für alle", fr="Note pour tous", es="Nota para todos")
E("events.empty", en="No events yet.", de="Noch keine Veranstaltungen.", fr="Aucun événement pour l’instant.",
  es="Todavía no hay eventos.")
E("events.pick_hint", en="Choose an event.", de="Wählen Sie eine Veranstaltung.", fr="Choisissez un événement.",
  es="Elija un evento.")
E("event.programme", en="Programme", de="Programm", fr="Programme", es="Programa")
E("event.programme_empty", en="No contributions yet. Add pieces that are ready to perform.",
  de="Noch keine Beiträge. Fügen Sie vorspielreife Werke hinzu.",
  fr="Aucune contribution pour l’instant. Ajoutez des morceaux prêts à jouer.",
  es="Todavía no hay intervenciones. Añada obras listas para tocar.")
E("event.label.contributions", en="Contributions:", de="Beiträge:", fr="Contributions :", es="Intervenciones:")
E("event.contributions", src="%n contribution(s)", en=["%n contribution", "%n contributions"],
  de=["%n Beitrag", "%n Beiträge"], fr=["%n contribution", "%n contributions"],
  es=["%n intervención", "%n intervenciones"])
E("event.external_count", src="%n external", en=["%n external", "%n external"], de=["%n extern", "%n extern"],
  fr=["%n externe", "%n externes"], es=["%n externa", "%n externas"])
E("event.add_ready", en="Ready piece", de="Vorspielreifes Werk", fr="Morceau prêt", es="Obra lista")
E("event.no_ready_pieces", en="No pieces are marked as “ready to perform” at the moment.",
  de="Zurzeit ist kein Werk als „vorspielreif“ markiert.",
  fr="Aucun morceau n’est actuellement marqué « prêt à jouer ».",
  es="Por ahora ninguna obra está marcada como «lista para tocar».")
E("event.reorder", en="Move (drag, or arrow keys)", de="Verschieben (ziehen oder Pfeiltasten)",
  fr="Déplacer (faire glisser ou flèches)", es="Mover (arrastrar o flechas)")
E("event.reorder_hint", en="To change the order, press and hold a contribution and drag it.",
  de="Zum Umsortieren einen Beitrag gedrückt halten und ziehen.",
  fr="Pour changer l’ordre, maintenez une contribution appuyée et faites-la glisser.",
  es="Para cambiar el orden, mantenga pulsada una intervención y arrástrela.")
E("metronome.pitch_down", en="Lower pitch", de="Tiefer stimmen", fr="Diapason plus bas", es="Afinación más baja")
E("metronome.pitch_up", en="Higher pitch", de="Höher stimmen", fr="Diapason plus haut", es="Afinación más alta")
E("more.birthdays_today", src="%n today", en=["%n today", "%n today"], de=["%n heute", "%n heute"],
  fr=["%n aujourd’hui", "%n aujourd’hui"], es=["%n hoy", "%n hoy"])
E("birthday.none_soon", en="No birthdays in the next weeks.", de="In den nächsten Wochen hat niemand Geburtstag.",
  fr="Aucun anniversaire dans les prochaines semaines.", es="No hay cumpleaños en las próximas semanas.")
E("reminders.empty", en="No reminders.", de="Keine Erinnerungen.", fr="Aucun rappel.", es="No hay recordatorios.")
E("settings.lists", en="Lists", de="Listen", fr="Listes", es="Listas")

# ---------------------------------------------------------------- sync (new)
E("sync.title", en="Sync", de="Synchronisation", fr="Synchronisation", es="Sincronización")
E("sync.all_synced", en="Everything is in sync", de="Alles synchron", fr="Tout est synchronisé",
  es="Todo está sincronizado")
E("sync.now", en="Sync now", de="Jetzt synchronisieren", fr="Synchroniser maintenant",
  es="Sincronizar ahora")
E("sync.in_progress", en="Syncing…", de="Synchronisiere ...", fr="Synchronisation…", es="Sincronizando…")
E("sync.failed", en="Sync failed: %1", de="Synchronisation fehlgeschlagen: %1",
  fr="Échec de la synchronisation : %1", es="Error de sincronización: %1", c="%1 = error text")
E("sync.last", en="Last sync: %1", de="Zuletzt synchronisiert: %1", fr="Dernière synchronisation : %1",
  es="Última sincronización: %1", c="%1 = relative time, e.g. '3 minutes ago'")
E("sync.minutes_ago", src="%n minute(s) ago",
  en=["%n minute ago", "%n minutes ago"], de=["vor %n Minute", "vor %n Minuten"],
  fr=["il y a %n minute", "il y a %n minutes"], es=["hace %n minuto", "hace %n minutos"])
E("sync.pair", en="Pair device", de="Gerät koppeln", fr="Associer un appareil", es="Vincular dispositivo")
E("sync.version.older", en="Older Qupil: shows new entries only after an update",
  de="Älteres Qupil: zeigt neue Einträge erst nach einem Update",
  fr="Qupil plus ancien : n’affiche les nouvelles entrées qu’après une mise à jour",
  es="Qupil más antiguo: muestra las entradas nuevas solo tras actualizar",
  c="Sync › Devices, under another device whose Qupil is older than this one")
E("sync.version.newer", en="Newer Qupil: please update Qupil on this device",
  de="Neueres Qupil: bitte Qupil auf diesem Gerät aktualisieren",
  fr="Qupil plus récent : veuillez mettre à jour Qupil sur cet appareil",
  es="Qupil más reciente: actualice Qupil en este dispositivo",
  c="Sync › Devices, under another device whose Qupil is newer than this one")
E("sync.device.last", en="Last sync: %1", de="Zuletzt: %1", fr="Dernière fois : %1", es="Última vez: %1",
  c="Sync › Devices, under another device: %1 = when it last synced, e.g. 'today 13:05'")
E("sync.devices.inactive", src="Not active anymore (%n)",
  en=["Not active anymore (%n)", "Not active anymore (%n)"],
  de=["Nicht mehr aktiv (%n)", "Nicht mehr aktiv (%n)"],
  fr=["Plus actif (%n)", "Plus actifs (%n)"],
  es=["Ya no activo (%n)", "Ya no activos (%n)"],
  c="Sync › Devices: fold-out for devices that did not sync for 30 days (older installs of a device, devices no longer used)")
E("sync.devices.inactive_hint",
  en="No sync for over 30 days. Often an earlier install of a device: a reinstall, a restored backup or replaced data "
     "make a new device for the sync. Removing deletes only the entry; the changes stay. A device still in use comes "
     "back with its next sync.",
  de="Seit über 30 Tagen nicht synchronisiert. Oft eine frühere Installation eines Geräts: Neuinstallation, "
     "wiederhergestelltes Backup oder ersetzte Daten ergeben für den Sync ein neues Gerät. Entfernen löscht nur den "
     "Eintrag, die Änderungen bleiben. Ein Gerät, das noch benutzt wird, erscheint beim nächsten Sync wieder.",
  fr="Aucune synchronisation depuis plus de 30 jours. Souvent une installation précédente d’un appareil : une "
     "réinstallation, une sauvegarde restaurée ou des données remplacées font un nouvel appareil pour la synchronisation. "
     "Supprimer n’efface que l’entrée ; les modifications restent. Un appareil encore utilisé réapparaît à sa prochaine "
     "synchronisation.",
  es="Sin sincronizar desde hace más de 30 días. A menudo una instalación anterior de un dispositivo: reinstalar, "
     "restaurar una copia o reemplazar los datos crea un dispositivo nuevo para la sincronización. Quitar solo borra la "
     "entrada; los cambios se mantienen. Un dispositivo que se sigue usando vuelve a aparecer en su próxima sincronización.",
  c="Sync › Devices, text in the fold-out of inactive devices")
E("sync.devices.remove", en="Remove", de="Entfernen", fr="Supprimer", es="Quitar",
  c="Sync › Devices › Not active anymore: removes a device's entry from the list")
E("sync.update.title", en="Please update Qupil", de="Bitte Qupil aktualisieren", fr="Veuillez mettre à jour Qupil",
  es="Actualice Qupil", c="Sync card: another device uses a newer Qupil")
E("sync.update.held_back", src="%n change(s) from a newer Qupil cannot be shown here yet",
  en=["%n change from a newer Qupil cannot be shown here yet", "%n changes from a newer Qupil cannot be shown here yet"],
  de=["%n Änderung von einem neueren Qupil kann hier noch nicht angezeigt werden",
      "%n Änderungen von einem neueren Qupil können hier noch nicht angezeigt werden"],
  fr=["%n modification venant d’un Qupil plus récent ne peut pas encore être affichée ici",
      "%n modifications venant d’un Qupil plus récent ne peuvent pas encore être affichées ici"],
  es=["%n cambio de un Qupil más reciente aún no se puede mostrar aquí",
      "%n cambios de un Qupil más reciente aún no se pueden mostrar aquí"],
  c="Sync card and sync page: changes received from another device with a newer Qupil")
E("sync.update.newer_on", en="%1 uses a newer Qupil", de="Auf %1 läuft ein neueres Qupil",
  fr="%1 utilise un Qupil plus récent", es="%1 usa un Qupil más reciente",
  c="Sync card: %1 = name(s) of the other device(s)")
E("sync.update.banner", en="Another device uses a newer Qupil. Please update Qupil on this device so that everything is shown here too.",
  de="Ein anderes Gerät nutzt ein neueres Qupil. Bitte aktualisieren Sie Qupil auf diesem Gerät, damit auch hier alles angezeigt wird.",
  fr="Un autre appareil utilise un Qupil plus récent. Veuillez mettre à jour Qupil sur cet appareil pour que tout s’affiche aussi ici.",
  es="Otro dispositivo usa un Qupil más reciente. Actualice Qupil en este dispositivo para que aquí también se muestre todo.",
  c="Sync page, at the top: another device has a newer Qupil")
E("sync.devices", en="Devices", de="Geräte", fr="Appareils", es="Dispositivos")
E("sync.device.this", en="This device", de="Dieses Gerät", fr="Cet appareil", es="Este dispositivo")
E("sync.nextcloud.connect", en="Connect to Nextcloud", de="Mit Nextcloud verbinden",
  fr="Se connecter à Nextcloud", es="Conectar con Nextcloud")
E("sync.nextcloud.server", en="Server address", de="Serveradresse", fr="Adresse du serveur",
  es="Dirección del servidor")
E("sync.nextcloud.login_browser", en="Sign in in the browser to give Qupil access.",
  de="Melden Sie sich im Browser an, um Qupil den Zugriff zu erlauben.",
  fr="Connectez-vous dans le navigateur pour autoriser Qupil à accéder à votre compte.",
  es="Inicie sesión en el navegador para dar acceso a Qupil.")
E("sync.wifi", en="Wi-Fi sync", de="WLAN-Sync", fr="Synchronisation Wi-Fi", es="Sincronización por Wi-Fi")
E("sync.e2e", en="End-to-end encrypted", de="Ende-zu-Ende-verschlüsselt", fr="Chiffré de bout en bout",
  es="Cifrado de extremo a extremo")
E("sync.local_network_permission",
  en="Qupil needs access to the local network to sync with your other devices over Wi-Fi.",
  de="Qupil benötigt Zugriff auf das lokale Netzwerk, um per WLAN mit Ihren anderen Geräten zu synchronisieren.",
  fr="Qupil a besoin d’accéder au réseau local pour se synchroniser en Wi-Fi avec vos autres appareils.",
  es="Qupil necesita acceso a la red local para sincronizarse por Wi-Fi con sus otros dispositivos.",
  c="iOS permission text (NSLocalNetworkUsageDescription).")
E("sync.status.off", en="Off – your data is only on this device", de="Aus – Ihre Daten sind nur auf diesem Gerät",
  fr="Désactivée – vos données sont uniquement sur cet appareil",
  es="Desactivada: sus datos solo están en este dispositivo")
E("sync.setup_short", en="Set up", de="Einrichten", fr="Configurer", es="Configurar")
E("sync.status.problem", en="Sync problem", de="Problem bei der Synchronisation", fr="Problème de synchronisation",
  es="Problema de sincronización")
E("sync.never", en="Not synced yet", de="Noch nicht synchronisiert", fr="Pas encore synchronisé",
  es="Aún no sincronizado")
E("sync.just_now", en="just now", de="gerade eben", fr="à l’instant", es="ahora mismo")
E("sync.today_at", en="today %1", de="heute %1", fr="aujourd’hui %1", es="hoy %1", c="%1 = time, e.g. 13:05")
E("sync.nextcloud.when", en="Nextcloud %1", de="Nextcloud %1", fr="Nextcloud %1", es="Nextcloud %1",
  c="%1 = when, e.g. '3 minutes ago' or 'today 13:05'")
E("sync.intro",
  en="Keep Qupil up to date on all your devices – through your own Nextcloud, directly over Wi-Fi or both together. "
     "Your data is encrypted before it leaves the device.",
  de="Halten Sie Qupil auf all Ihren Geräten auf dem gleichen Stand – über Ihre eigene Nextcloud, direkt per WLAN "
     "oder beides zusammen. Ihre Daten werden verschlüsselt, bevor sie das Gerät verlassen.",
  fr="Gardez Qupil à jour sur tous vos appareils – via votre propre Nextcloud, directement en Wi-Fi ou les deux "
     "ensemble. Vos données sont chiffrées avant de quitter l’appareil.",
  es="Mantenga Qupil al día en todos sus dispositivos, a través de su propio Nextcloud, directamente por Wi-Fi o con "
     "ambos a la vez. Sus datos se cifran antes de salir del dispositivo.")
E("sync.nextcloud.intro",
  en="Qupil stores its data encrypted in a folder named “Qupil” in your Nextcloud. You sign in in the browser – "
     "Qupil never sees your Nextcloud password.",
  de="Qupil legt seine Daten verschlüsselt im Ordner „Qupil“ Ihrer Nextcloud ab. Sie melden sich im Browser an – "
     "Ihr Nextcloud-Passwort sieht Qupil nie.",
  fr="Qupil enregistre ses données chiffrées dans un dossier « Qupil » de votre Nextcloud. Vous vous connectez "
     "dans le navigateur – Qupil ne voit jamais votre mot de passe Nextcloud.",
  es="Qupil guarda sus datos cifrados en una carpeta «Qupil» de su Nextcloud. Usted inicia sesión en el "
     "navegador: Qupil nunca ve su contraseña de Nextcloud.")
E("sync.nextcloud.waiting", en="Waiting for the sign-in in the browser …",
  de="Warte auf die Anmeldung im Browser ...", fr="En attente de la connexion dans le navigateur…",
  es="Esperando el inicio de sesión en el navegador…")
E("sync.nextcloud.connected_as", en="Signed in as %1 on %2", de="Angemeldet als %1 auf %2",
  fr="Connecté en tant que %1 sur %2", es="Sesión iniciada como %1 en %2", c="%1 = user name, %2 = server")
E("sync.nextcloud.disconnect", en="Disconnect", de="Verbindung trennen", fr="Se déconnecter", es="Desconectar")
E("sync.nextcloud.disconnect.confirm",
  en="Disconnect from Nextcloud? The data on this device stays, and your other devices are not affected.",
  de="Verbindung zur Nextcloud trennen? Die Daten auf diesem Gerät bleiben erhalten, Ihre anderen Geräte sind "
     "nicht betroffen.",
  fr="Se déconnecter de Nextcloud ? Les données de cet appareil sont conservées et vos autres appareils ne sont "
     "pas concernés.",
  es="¿Desconectar de Nextcloud? Los datos de este dispositivo se conservan y sus otros dispositivos no se ven "
     "afectados.")
E("sync.checking", en="Checking Nextcloud …", de="Prüfe Nextcloud ...", fr="Vérification de Nextcloud…",
  es="Comprobando Nextcloud…")
E("sync.password", en="Sync password", de="Sync-Passwort", fr="Mot de passe de synchronisation",
  es="Contraseña de sincronización")
E("sync.password.repeat", en="Repeat password", de="Passwort wiederholen", fr="Répéter le mot de passe",
  es="Repetir la contraseña")
E("sync.password.choose_title", en="Choose a sync password", de="Sync-Passwort festlegen",
  fr="Choisir un mot de passe de synchronisation", es="Elegir una contraseña de sincronización")
E("sync.password.choose_text",
  en="Your data is encrypted with this password before it leaves the device – not even the operator of the "
     "Nextcloud can read it. You need it on each of your other devices. It cannot be recovered, so keep it in a "
     "safe place.",
  de="Mit diesem Passwort werden Ihre Daten verschlüsselt, bevor sie das Gerät verlassen – selbst der Betreiber "
     "der Nextcloud kann sie nicht lesen. Sie brauchen es auf jedem weiteren Gerät. Es lässt sich nicht "
     "wiederherstellen, bewahren Sie es also gut auf.",
  fr="Vos données sont chiffrées avec ce mot de passe avant de quitter l’appareil – même l’opérateur du Nextcloud "
     "ne peut pas les lire. Il vous le faudra sur chacun de vos autres appareils. Il ne peut pas être récupéré : "
     "conservez-le en lieu sûr.",
  es="Sus datos se cifran con esta contraseña antes de salir del dispositivo: ni siquiera el operador del "
     "Nextcloud puede leerlos. La necesitará en cada uno de sus otros dispositivos. No se puede recuperar, así que "
     "guárdela en un lugar seguro.")
E("sync.password.enter_title", en="Enter the sync password", de="Sync-Passwort eingeben",
  fr="Saisir le mot de passe de synchronisation", es="Introducir la contraseña de sincronización")
E("sync.password.enter_text",
  en="This Nextcloud already holds Qupil data. Enter the sync password you chose on your first device.",
  de="In dieser Nextcloud liegen bereits Qupil-Daten. Geben Sie das Sync-Passwort ein, das Sie auf Ihrem ersten "
     "Gerät festgelegt haben.",
  fr="Ce Nextcloud contient déjà des données Qupil. Saisissez le mot de passe de synchronisation choisi sur votre "
     "premier appareil.",
  es="Este Nextcloud ya contiene datos de Qupil. Introduzca la contraseña de sincronización que eligió en su "
     "primer dispositivo.")
E("sync.password.too_short", en="At least 8 characters", de="Mindestens 8 Zeichen", fr="Au moins 8 caractères",
  es="Al menos 8 caracteres")
E("sync.password.mismatch", en="The passwords do not match", de="Die Passwörter stimmen nicht überein",
  fr="Les mots de passe ne correspondent pas", es="Las contraseñas no coinciden")
E("sync.password.show", en="Show password", de="Passwort anzeigen", fr="Afficher le mot de passe",
  es="Mostrar la contraseña")
E("sync.password.set", en="Save password and sync", de="Passwort festlegen und synchronisieren",
  fr="Enregistrer et synchroniser", es="Guardar y sincronizar")
E("sync.password.unlock", en="Unlock and sync", de="Entsperren und synchronisieren",
  fr="Déverrouiller et synchroniser", es="Desbloquear y sincronizar")
E("sync.join.title", en="The data on this device", de="Die Daten auf diesem Gerät", fr="Les données de cet appareil",
  es="Los datos de este dispositivo")
E("sync.join.replace", en="Replace with the data from Nextcloud", de="Durch die Daten aus der Nextcloud ersetzen",
  fr="Remplacer par les données du Nextcloud", es="Reemplazar por los datos del Nextcloud")
E("sync.join.replace.hint", en="Recommended. A backup of the data on this device is kept.",
  de="Empfohlen. Die Daten auf diesem Gerät werden vorher gesichert.",
  fr="Recommandé. Une sauvegarde des données de cet appareil est conservée.",
  es="Recomendado. Se guarda una copia de seguridad de los datos de este dispositivo.")
E("sync.join.merge", en="Merge with the data from Nextcloud", de="Mit den Daten aus der Nextcloud zusammenführen",
  fr="Fusionner avec les données du Nextcloud", es="Combinar con los datos del Nextcloud")
E("sync.join.merge.hint",
  en="Only if this data does not exist anywhere else – the same data twice (e.g. taken over from Qupil 1.x on two "
     "devices) leads to duplicate entries.",
  de="Nur wenn diese Daten sonst nirgends vorhanden sind – dieselben Daten doppelt (z. B. auf zwei Geräten aus "
     "Qupil 1.x übernommen) führen zu doppelten Einträgen.",
  fr="Seulement si ces données n’existent nulle part ailleurs – les mêmes données en double (p. ex. reprises de "
     "Qupil 1.x sur deux appareils) créent des doublons.",
  es="Solo si estos datos no existen en ningún otro lugar: los mismos datos dos veces (p. ej. importados de "
     "Qupil 1.x en dos dispositivos) generan entradas duplicadas.")
E("sync.join.start_over", en="Start over with the data on this device",
  de="Mit den Daten auf diesem Gerät neu beginnen", fr="Recommencer avec les données de cet appareil",
  es="Empezar de nuevo con los datos de este dispositivo")
E("sync.join.shared",
  en="The data on this device already belongs to this sync folder (e.g. synchronised over Wi-Fi). It is merged "
     "with the folder.",
  de="Die Daten auf diesem Gerät gehören schon zu diesem Sync-Ordner (z. B. per WLAN abgeglichen). Sie werden mit "
     "dem Ordner zusammengeführt.",
  fr="Les données de cet appareil appartiennent déjà à ce dossier de synchronisation (p. ex. synchronisées en "
     "Wi-Fi). Elles sont fusionnées avec le dossier.",
  es="Los datos de este dispositivo ya pertenecen a esta carpeta de sincronización (p. ej. sincronizados por "
     "Wi-Fi). Se combinan con la carpeta.")
E("sync.join.start_over.hint",
  en="The existing folder in Nextcloud is kept under a new name. Choose a new sync password; your other devices "
     "will ask for it.",
  de="Der bisherige Ordner in der Nextcloud bleibt unter neuem Namen erhalten. Legen Sie ein neues Sync-Passwort "
     "fest; Ihre anderen Geräte fragen danach.",
  fr="Le dossier existant du Nextcloud est conservé sous un autre nom. Choisissez un nouveau mot de passe ; vos "
     "autres appareils le demanderont.",
  es="La carpeta existente del Nextcloud se conserva con otro nombre. Elija una nueva contraseña de "
     "sincronización; sus otros dispositivos se la pedirán.")
E("sync.join.start_over.action", en="Start over and sync", de="Neu beginnen und synchronisieren",
  fr="Recommencer et synchroniser", es="Empezar de nuevo y sincronizar")
E("sync.auto", en="Sync automatically", de="Automatisch synchronisieren", fr="Synchroniser automatiquement",
  es="Sincronizar automáticamente")
E("sync.auto.hint", en="At start, shortly after changes and every 10 minutes.",
  de="Beim Start, kurz nach Änderungen und alle 10 Minuten.",
  fr="Au démarrage, peu après les modifications et toutes les 10 minutes.",
  es="Al iniciar, poco después de los cambios y cada 10 minutos.")
E("sync.device_name", en="Name of this device", de="Name dieses Geräts", fr="Nom de cet appareil",
  es="Nombre de este dispositivo")
E("sync.devices.none", en="No other devices yet.", de="Noch keine weiteren Geräte.",
  fr="Aucun autre appareil pour l’instant.", es="Aún no hay otros dispositivos.")
E("sync.error.server", en="No Nextcloud found at %1.", de="Unter %1 wurde keine Nextcloud gefunden.",
  fr="Aucun Nextcloud trouvé à l’adresse %1.", es="No se encontró ningún Nextcloud en %1.", c="%1 = server address")
E("sync.error.login_timeout", en="The sign-in in the browser took too long. Please try again.",
  de="Die Anmeldung im Browser hat zu lange gedauert. Bitte versuchen Sie es noch einmal.",
  fr="La connexion dans le navigateur a pris trop de temps. Veuillez réessayer.",
  es="El inicio de sesión en el navegador tardó demasiado. Inténtelo de nuevo.")
E("sync.error.access_denied", en="Nextcloud denied access. Please disconnect and connect again.",
  de="Die Nextcloud hat den Zugriff verweigert. Bitte trennen Sie die Verbindung und verbinden Sie sich neu.",
  fr="Nextcloud a refusé l’accès. Veuillez vous déconnecter puis vous reconnecter.",
  es="Nextcloud denegó el acceso. Desconéctese y vuelva a conectarse.")
E("sync.error.newer_version", en="Another device synchronises with a newer version of Qupil. Please update Qupil on this device too.",
  de="Ein anderes Gerät synchronisiert mit einer neueren Qupil-Version. Bitte aktualisieren Sie Qupil auch auf diesem Gerät.",
  fr="Un autre appareil synchronise avec une version plus récente de Qupil. Veuillez aussi mettre à jour Qupil sur cet appareil.",
  es="Otro dispositivo sincroniza con una versión más reciente de Qupil. Actualice Qupil también en este dispositivo.")
E("sync.error.replace", en="The data on this device could not be replaced.",
  de="Die Daten auf diesem Gerät konnten nicht ersetzt werden.",
  fr="Les données de cet appareil n’ont pas pu être remplacées.",
  es="No se pudieron reemplazar los datos de este dispositivo.")
E("sync.wrong_password", en="The sync password is wrong.", de="Das Sync-Passwort ist falsch.",
  fr="Le mot de passe de synchronisation est incorrect.", es="La contraseña de sincronización es incorrecta.")
E("sync.password_changed", en="The sync password was changed on another device. Please enter the new one.",
  de="Das Sync-Passwort wurde auf einem anderen Gerät geändert. Bitte geben Sie das neue ein.",
  fr="Le mot de passe de synchronisation a été modifié sur un autre appareil. Veuillez saisir le nouveau.",
  es="La contraseña de sincronización se cambió en otro dispositivo. Introduzca la nueva.")
E("sync.folder_missing", en="The Qupil folder in Nextcloud is gone. Choose a sync password to set it up again.",
  de="Der Qupil-Ordner in der Nextcloud ist nicht mehr da. Legen Sie ein Sync-Passwort fest, um ihn neu "
     "einzurichten.",
  fr="Le dossier Qupil du Nextcloud a disparu. Choisissez un mot de passe pour le recréer.",
  es="La carpeta Qupil del Nextcloud ya no existe. Elija una contraseña de sincronización para volver a crearla.")
E("sync.paused_after_replace",
  en="Sync is paused because the data on this device was replaced. Enter the sync password again.",
  de="Die Synchronisation ist pausiert, weil die Daten auf diesem Gerät ersetzt wurden. Geben Sie das "
     "Sync-Passwort erneut ein.",
  fr="La synchronisation est en pause car les données de cet appareil ont été remplacées. Saisissez à nouveau le "
     "mot de passe de synchronisation.",
  es="La sincronización está en pausa porque se reemplazaron los datos de este dispositivo. Vuelva a introducir "
     "la contraseña de sincronización.")
E("sync.waiting_for_data", en="This device is still empty and gets its data with the first sync.",
  de="Dieses Gerät ist noch leer und erhält seine Daten bei der ersten Synchronisation.",
  fr="Cet appareil est encore vide et recevra ses données lors de la première synchronisation.",
  es="Este dispositivo aún está vacío y recibirá sus datos en la primera sincronización.")
E("sync.wifi.when", en="Wi-Fi: %1 %2", de="WLAN: %1 %2", fr="Wi-Fi : %1 %2", es="Wi-Fi: %1 %2",
  c="%1 = device name, %2 = when, e.g. 'today 13:05'")
E("wifi.intro",
  en="Devices on the same Wi-Fi sync directly with each other – no server needed, while Qupil is open on both. "
     "Pair each device once.",
  de="Geräte im selben WLAN gleichen sich direkt miteinander ab – ganz ohne Server, solange Qupil auf beiden "
     "geöffnet ist. Koppeln Sie jedes Gerät einmal.",
  fr="Les appareils sur le même Wi-Fi se synchronisent directement entre eux – sans serveur, tant que Qupil est "
     "ouvert sur les deux. Associez chaque appareil une fois.",
  es="Los dispositivos en la misma Wi-Fi se sincronizan directamente entre sí, sin servidor, mientras Qupil esté "
     "abierto en ambos. Vincule cada dispositivo una vez.")
E("wifi.with_nextcloud",
  en="Works together with the Nextcloud: what arrives over Wi-Fi, Qupil passes on to the Nextcloud – and the other "
     "way round.",
  de="Lässt sich mit der Nextcloud zusammen nutzen: Was per WLAN ankommt, gibt Qupil auch an die Nextcloud weiter – "
     "und umgekehrt.",
  fr="Fonctionne avec le Nextcloud : ce qui arrive par Wi-Fi, Qupil le transmet aussi au Nextcloud – et "
     "inversement.",
  es="Funciona junto con Nextcloud: lo que llega por Wi-Fi, Qupil también lo pasa a Nextcloud, y al revés.")
E("wifi.enabled.hint", en="This device can be reached by your paired devices on the Wi-Fi.",
  de="Ihre gekoppelten Geräte erreichen dieses Gerät im WLAN.",
  fr="Vos appareils associés peuvent joindre cet appareil sur le Wi-Fi.",
  es="Sus dispositivos vinculados pueden acceder a este dispositivo en la Wi-Fi.")
E("wifi.code.title", en="Code of this device", de="Code dieses Geräts", fr="Code de cet appareil",
  es="Código de este dispositivo")
E("wifi.code.hint", en="Enter this code on the other device. Both devices need to be on the same Wi-Fi.",
  de="Geben Sie diesen Code auf dem anderen Gerät ein. Beide Geräte müssen im selben WLAN sein.",
  fr="Saisissez ce code sur l’autre appareil. Les deux appareils doivent être sur le même Wi-Fi.",
  es="Introduzca este código en el otro dispositivo. Ambos deben estar en la misma Wi-Fi.")
E("wifi.nearby", en="Devices nearby", de="Geräte in der Nähe", fr="Appareils à proximité",
  es="Dispositivos cercanos")
E("wifi.nearby.searching", en="Looking for devices … Tap “Pair device” on the other device too.",
  de="Suche nach Geräten ... Tippen Sie auch auf dem anderen Gerät auf „Gerät koppeln“.",
  fr="Recherche d’appareils… Touchez aussi « Associer un appareil » sur l’autre appareil.",
  es="Buscando dispositivos… Toque también «Vincular dispositivo» en el otro dispositivo.")
E("wifi.enter_code", en="Enter the code shown on %1", de="Code von %1 eingeben",
  fr="Saisir le code affiché sur %1", es="Introducir el código que muestra %1", c="%1 = device name")
E("wifi.code", en="Code", de="Code", fr="Code", es="Código")
E("wifi.pair", en="Pair", de="Koppeln", fr="Associer", es="Vincular")
E("wifi.connecting", en="Connecting …", de="Verbinde ...", fr="Connexion…", es="Conectando…")
E("wifi.by_address", en="Device not found? Pair by address", de="Gerät nicht gefunden? Per Adresse koppeln",
  fr="Appareil introuvable ? Associer par adresse", es="¿No aparece el dispositivo? Vincular por dirección")
E("wifi.address", en="Address of the other device", de="Adresse des anderen Geräts",
  fr="Adresse de l’autre appareil", es="Dirección del otro dispositivo")
E("wifi.own_address", en="Address of this device: %1", de="Adresse dieses Geräts: %1",
  fr="Adresse de cet appareil : %1", es="Dirección de este dispositivo: %1", c="%1 = IP address(es)")
E("wifi.paired_devices", en="Paired devices", de="Gekoppelte Geräte", fr="Appareils associés",
  es="Dispositivos vinculados")
E("wifi.none", en="No device paired yet.", de="Noch kein Gerät gekoppelt.",
  fr="Aucun appareil associé pour l’instant.", es="Aún no hay ningún dispositivo vinculado.")
E("wifi.online", en="nearby", de="in der Nähe", fr="à proximité", es="cerca")
E("wifi.offline", en="not nearby", de="nicht in der Nähe", fr="pas à proximité", es="no está cerca")
E("wifi.paused", en="Paused – please decide", de="Pausiert – bitte entscheiden", fr="En pause – à vous de choisir",
  es="En pausa: decida")
E("wifi.decide", en="Decide", de="Entscheiden", fr="Choisir", es="Decidir")
E("wifi.problem.unknown", en="No longer knows this device – please pair again",
  de="Kennt dieses Gerät nicht mehr – bitte neu koppeln",
  fr="Ne reconnaît plus cet appareil – veuillez l’associer à nouveau",
  es="Ya no reconoce este dispositivo: vuelva a vincularlo")
E("wifi.problem.version", en="Different Qupil version – please update both devices",
  de="Andere Qupil-Version – bitte beide Geräte aktualisieren",
  fr="Autre version de Qupil – veuillez mettre à jour les deux appareils",
  es="Otra versión de Qupil: actualice ambos dispositivos")
E("wifi.forget", en="Unpair", de="Kopplung aufheben", fr="Dissocier", es="Desvincular")
E("wifi.forget.confirm", en="Unpair %1? The data on both devices stays.",
  de="Kopplung mit %1 aufheben? Die Daten auf beiden Geräten bleiben erhalten.",
  fr="Dissocier %1 ? Les données des deux appareils sont conservées.",
  es="¿Desvincular %1? Los datos de ambos dispositivos se conservan.", c="%1 = device name")
E("wifi.join.title", en="Data on both devices", de="Daten auf beiden Geräten", fr="Données sur les deux appareils",
  es="Datos en ambos dispositivos")
E("wifi.join.text", en="%1 and this device both have data. How should they go together?",
  de="Auf %1 und auf diesem Gerät sind Daten. Wie sollen sie zusammenkommen?",
  fr="%1 et cet appareil contiennent tous deux des données. Comment les réunir ?",
  es="%1 y este dispositivo tienen datos. ¿Cómo deben combinarse?", c="%1 = device name")
E("wifi.join.replace", en="Replace the data on this device with that of %1",
  de="Daten auf diesem Gerät durch die von %1 ersetzen",
  fr="Remplacer les données de cet appareil par celles de %1",
  es="Reemplazar los datos de este dispositivo por los de %1", c="%1 = device name")
E("wifi.join.merge", en="Merge", de="Zusammenführen", fr="Fusionner", es="Combinar")
E("wifi.join.action", en="Sync", de="Synchronisieren", fr="Synchroniser", es="Sincronizar")
E("wifi.paired", en="Paired with %1", de="Gekoppelt mit %1", fr="Associé à %1", es="Vinculado con %1",
  c="%1 = device name")
E("wifi.error.gone", en="The device can no longer be seen. Are both on the same Wi-Fi?",
  de="Das Gerät ist nicht mehr zu sehen. Sind beide im selben WLAN?",
  fr="L’appareil n’est plus visible. Les deux sont-ils sur le même Wi-Fi ?",
  es="El dispositivo ya no está visible. ¿Están ambos en la misma Wi-Fi?")
E("wifi.error.address", en="Please enter an address like 192.168.1.23.",
  de="Bitte geben Sie eine Adresse wie 192.168.1.23 ein.", fr="Veuillez saisir une adresse comme 192.168.1.23.",
  es="Introduzca una dirección como 192.168.1.23.")
E("wifi.error.wrong_code", en="The code is not right. The other device now shows a new code.",
  de="Der Code stimmt nicht. Das andere Gerät zeigt jetzt einen neuen Code.",
  fr="Le code n’est pas correct. L’autre appareil affiche maintenant un nouveau code.",
  es="El código no es correcto. El otro dispositivo muestra ahora un código nuevo.")
E("wifi.error.wrong_code_here", en="A wrong code was entered on another device. This device shows a new code now.",
  de="Auf einem anderen Gerät wurde ein falscher Code eingegeben. Dieses Gerät zeigt jetzt einen neuen Code.",
  fr="Un code erroné a été saisi sur un autre appareil. Cet appareil affiche maintenant un nouveau code.",
  es="Se introdujo un código erróneo en otro dispositivo. Este dispositivo muestra ahora un código nuevo.")
E("wifi.error.not_pairing", en="The other device no longer shows a code. Tap “Pair device” there.",
  de="Das andere Gerät zeigt keinen Code mehr. Tippen Sie dort auf „Gerät koppeln“.",
  fr="L’autre appareil n’affiche plus de code. Touchez « Associer un appareil » sur celui-ci.",
  es="El otro dispositivo ya no muestra ningún código. Toque «Vincular dispositivo» en él.")
E("wifi.error.connect", en="Could not reach the other device (%1).",
  de="Keine Verbindung zum anderen Gerät (%1).", fr="Impossible de joindre l’autre appareil (%1).",
  es="No se pudo conectar con el otro dispositivo (%1).", c="%1 = technical reason")
E("wifi.error.version", en="The other device has a different version of Qupil. Please install the latest version on both devices.",
  de="Auf dem anderen Gerät läuft eine andere Qupil-Version. Bitte installieren Sie auf beiden Geräten die neueste Version.",
  fr="L’autre appareil utilise une autre version de Qupil. Veuillez installer la dernière version sur les deux appareils.",
  es="El otro dispositivo tiene otra versión de Qupil. Instale la versión más reciente en ambos dispositivos.")
# ---------------------------------------------------------------- library, instruments, archive, documents (new)
E("library.empty", en="No sheet music in the library yet.", de="Noch keine Noten in der Bibliothek.",
  fr="Aucune partition dans la bibliothèque pour l’instant.", es="Aún no hay partituras en la biblioteca.")
E("library.search", en="Search sheet music", de="Noten suchen", fr="Rechercher des partitions",
  es="Buscar partituras")
E("library.new", en="New sheet music", de="Neue Noten", fr="Nouvelle partition", es="Nueva partitura")
E("library.edit", en="Sheet music", de="Noten", fr="Partition", es="Partitura")
E("library.lent_to_since", en="Lent to %1 since %2", de="Verliehen an %1 seit %2", fr="Prêtée à %1 depuis le %2",
  es="Prestada a %1 desde el %2", c="%1 = student, %2 = date")
E("library.lend_to_student", en="Lend to", de="Verleihen an", fr="Prêter à", es="Prestar a")
E("library.lend", en="Lend", de="Verleihen", fr="Prêter", es="Prestar")
E("library.return", en="Returned", de="Zurückgegeben", fr="Rendue", es="Devuelta")
E("library.title_required", en="Please enter a title.", de="Bitte geben Sie einen Titel ein.",
  fr="Veuillez saisir un titre.", es="Introduzca un título.")
E("library.delete.confirm", en="Delete “%1” from the library?", de="„%1“ aus der Bibliothek löschen?",
  fr="Supprimer « %1 » de la bibliothèque ?", es="¿Eliminar «%1» de la biblioteca?", c="%1 = title")
E("more.rental_count", src="%n rental instrument(s)", en=["%n rental instrument", "%n rental instruments"],
  de=["%n Leihinstrument", "%n Leihinstrumente"], fr=["%n instrument de location", "%n instruments de location"],
  es=["%n instrumento de alquiler", "%n instrumentos de alquiler"])
E("instruments.rentals", en="Rental instruments", de="Leihinstrumente", fr="Instruments de location",
  es="Instrumentos de alquiler")
E("instruments.empty", en="No student has an instrument entered yet.",
  de="Bei noch keinem Schüler ist ein Instrument eingetragen.",
  fr="Aucun instrument n’est encore indiqué pour les élèves.", es="Aún no se ha indicado ningún instrumento.")
E("instruments.choices", en="Instruments to choose from", de="Instrumente zur Auswahl",
  fr="Instruments proposés", es="Instrumentos para elegir")
E("archive.empty", en="No archived students yet.", de="Noch keine archivierten Schüler.",
  fr="Aucun élève archivé pour l’instant.", es="Aún no hay alumnos archivados.")
E("archive.archived_on", en="Archived on %1", de="Archiviert am %1", fr="Archivé le %1", es="Archivado el %1",
  c="%1 = date")
E("archive.saved", en="Archive entry for %1 saved.", de="Archiveintrag für %1 gespeichert.",
  fr="Entrée d’archive enregistrée pour %1.", es="Entrada de archivo guardada para %1.", c="%1 = name")
E("setup.error.keep_unreadable",
  en="The earlier data could not be moved to the backups folder, so nothing was replaced.",
  de="Die bisherigen Daten ließen sich nicht in den Ordner mit den Sicherungen verschieben; deshalb wurde nichts ersetzt.",
  fr="Les données précédentes n’ont pas pu être déplacées dans le dossier des sauvegardes ; rien n’a donc été remplacé.",
  es="No se pudieron mover los datos anteriores a la carpeta de copias de seguridad, por lo que no se ha reemplazado nada.",
  c="Inserted into setup.error.failed as %1")
E("archive.doc.tasks", en="Tasks", de="Aufgaben", fr="Devoirs", es="Tareas", c="Archive entry: heading of a lesson's practice-book tasks")
E("archive.doc.given", en="Given", de="Vergeben am", fr="Donné le", es="Asignada el", c="Archive entry: column, date a task was given")
E("archive.doc.kind", en="Kind", de="Art", fr="Type", es="Tipo", c="Archive entry: column, practise or to-do")
E("archive.doc.finished", en="Finished", de="Erledigt am", fr="Terminé le", es="Terminada el", c="Archive entry: column, date a task was finished")
E("archive.doc.feedback", en="Last answer", de="Letzte Rückmeldung", fr="Dernière réponse", es="Última respuesta", c="Archive entry: column, the student's last feedback")
E("archive.doc.events", en="Recitals and events", de="Vorspiele und Veranstaltungen", fr="Auditions et événements", es="Audiciones y eventos")
E("archive.doc.loans", en="Lent music", de="Leihnoten", fr="Partitions prêtées", es="Partituras prestadas")
E("archive.doc.lent_since", en="Lent since", de="Verliehen seit", fr="Prêtée depuis", es="Prestada desde")
E("archive.doc.open_plans", en="Open plans", de="Offene Planungen", fr="Préparations ouvertes", es="Planificaciones pendientes")
E("archive.doc.question", en="Question", de="Frage", fr="Question", es="Pregunta")
E("archive.doc.read", en="Read", de="Gelesen", fr="Lue", es="Leída", c="Archive entry: column, whether the teacher marked the question as read")
E("archive.doc.internal", en="For the internal archive only", de="Nur für das interne Archiv", fr="Uniquement pour les archives internes", es="Solo para el archivo interno")
E("archive.doc.internal_hint", en="This part is not in the PDF.", de="Dieser Teil steht nicht in der PDF.",
  fr="Cette partie ne figure pas dans le PDF.", es="Esta parte no aparece en el PDF.")
E("backup.safety_failed",
  en="No checked backup of the data that is there could be made, so nothing was replaced. Is there enough free space?",
  de="Von den vorhandenen Daten ließ sich keine geprüfte Sicherung anlegen; deshalb wurde nichts ersetzt. Ist genug Speicherplatz frei?",
  fr="Aucune sauvegarde vérifiée des données existantes n’a pu être créée ; rien n’a donc été remplacé. Reste-t-il assez d’espace libre ?",
  es="No se pudo crear una copia de seguridad comprobada de los datos existentes, por lo que no se ha reemplazado nada. ¿Hay suficiente espacio libre?")
E("app.already_running",
  en="Qupil is already open (perhaps in another window, or an older copy). Please use that one; two at the same time could get in each other's way with the data.",
  de="Qupil ist schon geöffnet (vielleicht in einem anderen Fenster oder als ältere Kopie). Bitte dort weiterarbeiten; zwei gleichzeitig könnten sich bei den Daten in die Quere kommen.",
  fr="Qupil est déjà ouvert (peut-être dans une autre fenêtre ou une ancienne copie). Veuillez continuer dans celui-ci ; deux en même temps pourraient se gêner avec les données.",
  es="Qupil ya está abierto (quizá en otra ventana o una copia antigua). Siga en ese; dos a la vez podrían estorbarse con los datos.")
E("archive.failed", en="Archive entry not saved", de="Archiveintrag nicht gespeichert",
  fr="Entrée d’archive non enregistrée", es="Entrada de archivo no guardada", c="Dialog title")
E("archive.failed_detail", en="The archive entry could not be saved and checked. Nothing was deleted.",
  de="Der Archiveintrag ließ sich nicht speichern und prüfen. Es wurde nichts gelöscht.",
  fr="L’entrée d’archive n’a pas pu être enregistrée et vérifiée. Rien n’a été supprimé.",
  es="No se pudo guardar y comprobar la entrada de archivo. No se ha eliminado nada.")
E("sync.student_back.title", en="%1 is back", de="%1 ist wieder da",
  fr="%1 est de retour", es="%1 está de vuelta", c="Dialog title; %1: a student's name or the title of an event")
E("sync.student_back",
  en="There was still an entry that was not known when deleting, here or on another device. So that nothing gets lost, %1 is in the list of students again, without a lesson time. After reading it, please archive and delete once more. Questions and answers from the practice book are then in the archive.",
  de="Es gab noch einen Eintrag, der beim Löschen nicht bekannt war, hier oder auf einem anderen Gerät. Damit nichts verloren geht, steht %1 wieder in der Schülerliste, ohne Unterrichtstermin. Nach dem Lesen bitte noch einmal archivieren und löschen. Fragen und Antworten aus dem Übeheft stehen dann im Archiv.",
  fr="Il y avait encore une entrée, inconnue au moment de la suppression, ici ou sur un autre appareil. Pour que rien ne se perde, %1 figure de nouveau dans la liste des élèves, sans horaire de cours. Après lecture, veuillez archiver et supprimer encore une fois. Les questions et réponses du cahier d’exercices se trouvent ensuite dans l’archive.",
  es="Había todavía una entrada que no se conocía al eliminar, aquí o en otro dispositivo. Para que no se pierda nada, %1 vuelve a estar en la lista de alumnos, sin horario de clase. Después de leerla, archive y elimine una vez más. Las preguntas y respuestas del cuaderno de práctica estarán entonces en el archivo.",
  c="%1: a student's name")
E("sync.event_back",
  en="Something in this event had been changed, here or on another device, that was not known when deleting. So that nothing gets lost, the event is in the list again with its programme. After reading it, please archive and delete once more.",
  de="An dieser Veranstaltung war hier oder auf einem anderen Gerät etwas geändert, das beim Löschen nicht bekannt war. Damit nichts verloren geht, steht sie mit ihrem Programm wieder in der Liste. Nach dem Lesen bitte noch einmal archivieren und löschen.",
  fr="Quelque chose avait été modifié dans cet événement, ici ou sur un autre appareil, inconnu au moment de la suppression. Pour que rien ne se perde, il figure de nouveau dans la liste avec son programme. Après lecture, veuillez archiver et supprimer encore une fois.",
  es="Aquí o en otro dispositivo se había cambiado algo de este evento que no se conocía al eliminar. Para que no se pierda nada, vuelve a estar en la lista con su programa. Después de leerlo, archive y elimine una vez más.",
  c="Dialog; the title says which event is back")
E("archive.pdf_marks",
  en="The PDF was not made: the internal part of this archive entry is not clearly marked, so it could end up in the PDF. The entry itself is unchanged.",
  de="Die PDF wurde nicht erstellt: Der interne Teil dieses Archiveintrags ist nicht eindeutig markiert und könnte sonst in die PDF gelangen. Der Eintrag selbst ist unverändert.",
  fr="Le PDF n’a pas été créé : la partie interne de cette entrée d’archive n’est pas clairement marquée et pourrait se retrouver dans le PDF. L’entrée elle-même est inchangée.",
  es="No se ha creado el PDF: la parte interna de esta entrada de archivo no está marcada con claridad y podría acabar en el PDF. La entrada en sí no ha cambiado.")
E("student.delete_kept_link_works",
  en="The student's link to Qupil Practice still works, and this device cannot remove it: it was made with a different Nextcloud or a different Nextcloud account. The student stays for now. Please try again on a device connected to the Nextcloud account the coupling was made with. An archive entry made before is kept.",
  de="Der Link des Schülers zu Qupil Üben funktioniert noch, und dieses Gerät kann ihn nicht entfernen: Er wurde mit einer anderen Nextcloud oder einem anderen Nextcloud-Konto angelegt. Der Schüler bleibt vorerst erhalten. Bitte auf einem Gerät mit dem Nextcloud-Konto, mit dem gekoppelt wurde, noch einmal versuchen. Ein schon angelegter Archiveintrag bleibt bestehen.",
  fr="Le lien de l’élève vers Qupil Practice fonctionne encore, et cet appareil ne peut pas le supprimer : il a été créé avec un autre Nextcloud ou un autre compte Nextcloud. L’élève est conservé pour l’instant. Veuillez réessayer sur un appareil connecté au compte Nextcloud utilisé pour le couplage. Une entrée d’archive déjà créée est conservée.",
  es="El enlace del alumno a Qupil Practice sigue funcionando y este dispositivo no puede eliminarlo: se creó con otro Nextcloud u otra cuenta de Nextcloud. El alumno se conserva por ahora. Vuelva a intentarlo en un dispositivo conectado a la cuenta de Nextcloud con la que se hizo el vínculo. Una entrada de archivo ya creada se conserva.")
E("booklet.error.link_works",
  en="The link still works: it was made with a different Nextcloud or a different Nextcloud account and can only be ended there.",
  de="Der Link funktioniert noch: Er wurde mit einer anderen Nextcloud oder einem anderen Nextcloud-Konto angelegt und lässt sich nur dort beenden.",
  fr="Le lien fonctionne encore : il a été créé avec un autre Nextcloud ou un autre compte Nextcloud et ne peut être arrêté que là-bas.",
  es="El enlace sigue funcionando: se creó con otro Nextcloud u otra cuenta de Nextcloud y solo puede terminarse allí.")
E("student.delete_kept", en="Student not deleted", de="Schüler nicht gelöscht",
  fr="Élève non supprimé", es="Alumno no eliminado", c="Dialog title")
E("student.delete_kept_no_cloud",
  en="The student is coupled with Qupil Practice. This device has no connection to the Nextcloud, so the coupling cannot be ended from here, and the student stays for now. Please try again later or on another device. An archive entry made before is kept.",
  de="Der Schüler ist mit Qupil Üben gekoppelt. Dieses Gerät hat keine Verbindung zur Nextcloud, deshalb lässt sich die Kopplung von hier aus nicht beenden, und der Schüler bleibt vorerst erhalten. Bitte später oder auf einem anderen Gerät noch einmal versuchen. Ein schon angelegter Archiveintrag bleibt bestehen.",
  fr="L’élève est couplé à Qupil Practice. Cet appareil n’a pas de connexion au Nextcloud ; le couplage ne peut donc pas être arrêté d’ici et l’élève est conservé pour l’instant. Veuillez réessayer plus tard ou sur un autre appareil. Une entrée d’archive déjà créée est conservée.",
  es="El alumno está vinculado con Qupil Practice. Este dispositivo no tiene conexión con Nextcloud, así que el vínculo no se puede terminar desde aquí y el alumno se conserva por ahora. Vuelva a intentarlo más tarde o en otro dispositivo. Una entrada de archivo ya creada se conserva.")
E("student.delete_kept_offline",
  en="The connection to the Nextcloud did not work (no internet?), so the coupling with Qupil Practice could not be ended. The student stays for now; please try again later. An archive entry made before is kept.",
  de="Die Verbindung zur Nextcloud hat nicht geklappt (kein Internet?), deshalb ließ sich die Kopplung mit Qupil Üben nicht beenden. Der Schüler bleibt vorerst erhalten; bitte später noch einmal versuchen. Ein schon angelegter Archiveintrag bleibt bestehen.",
  fr="La connexion au Nextcloud n’a pas fonctionné (pas d’internet ?) ; le couplage avec Qupil Practice n’a donc pas pu être arrêté. L’élève est conservé pour l’instant ; veuillez réessayer plus tard. Une entrée d’archive déjà créée est conservée.",
  es="La conexión con Nextcloud no funcionó (¿sin internet?), así que no se pudo terminar el vínculo con Qupil Practice. El alumno se conserva por ahora; vuelva a intentarlo más tarde. Una entrada de archivo ya creada se conserva.")
E("student.delete_failed", en="Deleting did not work. The student's data is unchanged.",
  de="Das Löschen hat nicht geklappt. Die Daten des Schülers sind unverändert.",
  fr="La suppression n’a pas fonctionné. Les données de l’élève sont inchangées.",
  es="No se pudo eliminar. Los datos del alumno no han cambiado.")
E("archive.hint", en="Archive entries are read-only records: personal data, lessons, notes, pieces and activities "
     "at the time of archiving.",
  de="Archiveinträge sind feste Aufzeichnungen: persönliche Daten, Unterricht, Notizen, Werke und Aktivitäten zum "
     "Zeitpunkt der Archivierung.",
  fr="Les entrées d’archive sont des relevés figés : données personnelles, cours, notes, œuvres et activités au "
     "moment de l’archivage.",
  es="Las entradas de archivo son registros fijos: datos personales, clases, notas, obras y actividades en el "
     "momento de archivar.")
E("event.archive", en="Archive", de="Archivieren", fr="Archiver", es="Archivar")
E("events.archive.title", en="Archived events", de="Archivierte Veranstaltungen", fr="Événements archivés",
  es="Eventos archivados")
E("events.archive.empty", en="No archived events yet.", de="Noch keine archivierten Veranstaltungen.",
  fr="Aucun événement archivé pour l’instant.", es="Aún no hay eventos archivados.")
E("doc.timetable.title", en="Timetable", de="Stundenplan", fr="Emploi du temps", es="Horario")
E("doc.as_of", en="As of %1", de="Stand: %1", fr="État au %1", es="Actualizado el %1", c="%1 = date")
E("doc.total_years", src="%n year(s) in total", en=["%n year in total", "%n years in total"],
  de=["insgesamt %n Jahr", "insgesamt %n Jahre"], fr=["%n an au total", "%n ans au total"],
  es=["%n año en total", "%n años en total"])
E("doc.error.write", en="The document could not be created.", de="Das Dokument konnte nicht erstellt werden.",
  fr="Le document n’a pas pu être créé.", es="No se pudo crear el documento.")
E("doc.save_title", en="Save document", de="Dokument speichern", fr="Enregistrer le document",
  es="Guardar documento")
E("doc.saved", en="“%1” saved.", de="„%1“ wurde gespeichert.", fr="« %1 » a été enregistré.",
  es="Se guardó «%1».", c="After saving a PDF where the user chose; %1 = file name")
E("doc.error.open", en="The document was saved but could not be opened: %1",
  de="Das Dokument wurde gespeichert, konnte aber nicht geöffnet werden: %1",
  fr="Le document a été enregistré mais n’a pas pu être ouvert : %1",
  es="El documento se guardó, pero no se pudo abrir: %1", c="%1 = file path")
E("doc.create", en="Create PDF", de="PDF erstellen", fr="Créer le PDF", es="Crear PDF")
E("doc.dayview.lines", en="lines", de="Zeilen", fr="lignes", es="líneas")
E("import.csv.rows", src="%n entries in the file", en=["%n entry in the file", "%n entries in the file"],
  de=["%n Eintrag in der Datei", "%n Einträge in der Datei"], fr=["%n entrée dans le fichier", "%n entrées dans le fichier"],
  es=["%n entrada en el archivo", "%n entradas en el archivo"])
E("import.csv.action", en="Import", de="Importieren", fr="Importer", es="Importar")
E("import.csv.hint", en="Each row with a name becomes a new student. Lessons can be added afterwards.",
  de="Jede Zeile mit einem Namen wird ein neuer Schüler. Den Unterricht können Sie danach zuordnen.",
  fr="Chaque ligne avec un nom devient un nouvel élève. Les cours peuvent être ajoutés ensuite.",
  es="Cada fila con un nombre se convierte en un alumno nuevo. Las clases se pueden asignar después.")
E("settings.this_device", en="On this device", de="Auf diesem Gerät", fr="Sur cet appareil", es="En este dispositivo")
E("settings.all_devices", en="For all devices", de="Für alle Geräte", fr="Pour tous les appareils",
  es="Para todos los dispositivos", c="Settings that are stored with the data and synced")
E("settings.device_only", en="These settings apply to this device only.", de="Diese Einstellungen gelten nur für dieses Gerät.",
  fr="Ces réglages ne s’appliquent qu’à cet appareil.", es="Estos ajustes solo se aplican a este dispositivo.")
E("settings.alerts", en="Alerts and sounds", de="Hinweise und Klänge", fr="Alertes et sons", es="Avisos y sonidos")
E("settings.lessons_events", en="Lessons and events", de="Unterricht und Veranstaltungen", fr="Cours et événements",
  es="Clases y eventos")
E("settings.data", en="Data and backups", de="Daten und Backups", fr="Données et sauvegardes",
  es="Datos y copias de seguridad")
E("settings.summary", en="Sync, appearance, data", de="Sync, Darstellung, Daten", fr="Synchro, apparence, données",
  es="Sincronización, apariencia, datos", c="Short hint next to Settings on the More page")
E("settings.lesson_end.hint", en="A sound and a message while Qupil is open.",
  de="Ein Klang und eine Meldung, solange Qupil geöffnet ist.",
  fr="Un son et un message tant que Qupil est ouvert.", es="Un sonido y un mensaje mientras Qupil está abierto.")
E("app.old_setup.title", en="Older Qupil still installed", de="Ältere Qupil-Version gefunden",
  fr="Une ancienne version de Qupil est encore installée", es="Todavía hay una versión anterior de Qupil instalada")
E("app.old_setup.text",
  en="Qupil %1, installed with a setup program, is still on this computer. You now use Qupil from the Microsoft Store, which updates itself. Remove the older version so that there is only one Qupil in the Start menu? Your data stays as it is.",
  de="Auf diesem Computer ist noch Qupil %1 installiert, das mit einem Setup-Programm eingerichtet wurde. Sie verwenden jetzt Qupil aus dem Microsoft Store, das sich selbst aktualisiert. Soll die ältere Version entfernt werden, damit nur noch ein Qupil im Startmenü steht? Ihre Daten bleiben unverändert erhalten.",
  fr="Qupil %1, installé avec un programme d’installation, se trouve encore sur cet ordinateur. Vous utilisez maintenant Qupil du Microsoft Store, qui se met à jour tout seul. Supprimer l’ancienne version pour qu’il n’y ait plus qu’un seul Qupil dans le menu Démarrer ? Vos données restent telles quelles.",
  es="Qupil %1, instalado con un programa de instalación, sigue en este equipo. Ahora usa Qupil de Microsoft Store, que se actualiza solo. ¿Quitar la versión anterior para que solo haya un Qupil en el menú Inicio? Sus datos se quedan como están.",
  c="%1 = version of the Qupil installed with the setup, e.g. 2.0.0 (nightly-67ea0fa)")
E("app.old_setup.remove", en="Remove older version", de="Ältere Version entfernen",
  fr="Supprimer l’ancienne version", es="Quitar la versión anterior")
E("app.old_setup.later", en="Later", de="Später", fr="Plus tard", es="Más tarde")
E("app.old_setup.removed", en="The older Qupil has been removed. Your data is unchanged.",
  de="Die ältere Qupil-Version wurde entfernt. Ihre Daten sind unverändert.",
  fr="L’ancienne version de Qupil a été supprimée. Vos données sont inchangées.",
  es="Se ha quitado la versión anterior de Qupil. Sus datos no han cambiado.")
E("app.old_setup.failed",
  en="The older Qupil could not be removed. You can remove it under Settings › Apps › Installed apps.",
  de="Die ältere Qupil-Version konnte nicht entfernt werden. Sie können sie unter Einstellungen › Apps › Installierte Apps entfernen.",
  fr="L’ancienne version de Qupil n’a pas pu être supprimée. Vous pouvez la supprimer dans Paramètres › Applications › Applications installées.",
  es="No se pudo quitar la versión anterior de Qupil. Puede quitarla en Configuración › Aplicaciones › Aplicaciones instaladas.")
E("app.build", en="Build %1", de="Build %1", fr="Build %1", es="Build %1", c="%1 = commit, e.g. 8828322")
E("testmode.badge", en="Sample data", de="Testdaten", fr="Données d'essai", es="Datos de prueba",
  c="Test mode label: invented data instead of the real data")
E("testmode.end", en="End", de="Beenden", fr="Quitter", es="Salir")
E("testmode.on", en="Sample data: your real data stays untouched", de="Testdaten: Ihre echten Daten bleiben unberührt",
  fr="Données d'essai : vos vraies données restent intactes", es="Datos de prueba: sus datos reales no se tocan")
E("testmode.off", en="Your real data again", de="Wieder Ihre echten Daten", fr="De nouveau vos vraies données",
  es="De nuevo sus datos reales")
E("testmode.taps_on", src="%n more tap(s) for sample data", en=["%n more tap for sample data", "%n more taps for sample data"],
  de=["Noch %n× tippen für Testdaten", "Noch %n× tippen für Testdaten"],
  fr=["Encore %n appui pour les données d'essai", "Encore %n appuis pour les données d'essai"],
  es=["%n toque más para datos de prueba", "%n toques más para datos de prueba"])
E("testmode.taps_off", src="%n more tap(s) for your real data", en=["%n more tap for your real data", "%n more taps for your real data"],
  de=["Noch %n× tippen für Ihre echten Daten", "Noch %n× tippen für Ihre echten Daten"],
  fr=["Encore %n appui pour vos vraies données", "Encore %n appuis pour vos vraies données"],
  es=["%n toque más para sus datos reales", "%n toques más para sus datos reales"])
E("testmode.preparing", en="Preparing sample data …", de="Testdaten werden angelegt …", fr="Préparation des données d'essai …",
  es="Preparando datos de prueba …")
E("testmode.sync_off", en="Sample data: syncing is off, nothing goes to your other devices or Nextcloud.",
  de="Testdaten: Der Abgleich ist aus, nichts geht an Ihre anderen Geräte oder die Nextcloud.",
  fr="Données d'essai : la synchronisation est désactivée, rien ne va à vos autres appareils ni à Nextcloud.",
  es="Datos de prueba: la sincronización está desactivada, nada va a sus otros dispositivos ni a Nextcloud.")
E("testmode.reset", en="Reset sample data", de="Testdaten zurücksetzen",
  fr="Réinitialiser les données d'essai", es="Restablecer los datos de prueba",
  c="Button in the sample-data bar and confirmation title")
E("testmode.reset.confirm",
  en="All changes to the invented sample data will be lost. Your real data is not touched.",
  de="Alle Änderungen an den erfundenen Testdaten gehen verloren. Ihre echten Daten bleiben unberührt.",
  fr="Toutes les modifications des données d'essai inventées seront perdues. Vos vraies données ne sont pas touchées.",
  es="Se perderán todos los cambios en los datos de prueba inventados. Sus datos reales no se modifican.")
E("work.no_thread", en="That did not work just now. Please try again.",
  de="Das ging gerade nicht. Bitte noch einmal versuchen.",
  fr="Cela n’a pas fonctionné pour l’instant. Veuillez réessayer.",
  es="Ahora mismo no ha funcionado. Vuelva a intentarlo.")
E("wifi.error.pair_dropped", en="Other data was opened while the devices were pairing, so the pairing does not count for this device. Please pair them once more.",
  de="Während des Koppelns wurden andere Daten geöffnet, deshalb gilt das Koppeln auf diesem Gerät nicht. Bitte koppeln Sie die Geräte noch einmal.",
  fr="D’autres données ont été ouvertes pendant l’association, elle ne compte donc pas pour cet appareil. Veuillez associer les appareils encore une fois.",
  es="Mientras se vinculaban los dispositivos se abrieron otros datos, así que la vinculación no vale para este dispositivo. Vuelva a vincularlos.")
E("sync.replace_empty", en="The Nextcloud folder holds no data yet – nothing was replaced, your data stay as they are. To put them into the folder, choose “Merge with the data from Nextcloud”.",
  de="Im Nextcloud-Ordner liegen noch keine Daten – es wurde nichts ersetzt, Ihre Daten bleiben, wie sie sind. Um sie in den Ordner zu bringen, wählen Sie „Mit den Daten aus der Nextcloud zusammenführen“.",
  fr="Le dossier Nextcloud ne contient encore aucune donnée – rien n’a été remplacé, vos données restent telles quelles. Pour les mettre dans le dossier, choisissez « Fusionner avec les données du Nextcloud ».",
  es="La carpeta de Nextcloud aún no contiene datos: no se ha reemplazado nada y sus datos siguen igual. Para ponerlos en la carpeta, elija «Combinar con los datos del Nextcloud».")
E("sync.replace_unreadable", en="The data in the Nextcloud folder could not be read – nothing was replaced. Please try again.",
  de="Die Daten im Nextcloud-Ordner ließen sich nicht lesen – es wurde nichts ersetzt. Bitte noch einmal versuchen.",
  fr="Les données du dossier Nextcloud n’ont pas pu être lues – rien n’a été remplacé. Veuillez réessayer.",
  es="No se pudieron leer los datos de la carpeta de Nextcloud: no se ha reemplazado nada. Vuelva a intentarlo.")
E("sync.folder_other", en="The Nextcloud folder now holds other data than this device – nothing was joined or uploaded. If Qupil asks about the data, choose what is to happen with them; then enter the password of the folder.",
  de="Im Nextcloud-Ordner liegen inzwischen andere Daten als auf diesem Gerät – es wurde nichts zusammengeführt und nichts hochgeladen. Fragt Qupil nach den Daten, wählen Sie aus, was mit ihnen geschehen soll; geben Sie danach das Passwort des Ordners ein.",
  fr="Le dossier Nextcloud contient maintenant d’autres données que cet appareil – rien n’a été fusionné ni envoyé. Si Qupil pose une question sur les données, choisissez ce qu’il faut en faire ; saisissez ensuite le mot de passe du dossier.",
  es="La carpeta de Nextcloud contiene ahora otros datos que este dispositivo: no se ha combinado ni subido nada. Si Qupil pregunta por los datos, elija qué debe ocurrir con ellos; después introduzca la contraseña de la carpeta.")
E("sync.folder_kept", en="The Qupil folder in the Nextcloud held data without a usable key file (“key.json”). It is kept there under the name “%1”.",
  de="Im Qupil-Ordner der Nextcloud lagen Daten ohne brauchbare Schlüsseldatei („key.json“). Er bleibt dort unter dem Namen „%1“ erhalten.",
  fr="Le dossier Qupil du Nextcloud contenait des données sans fichier de clé utilisable (« key.json »). Il y reste conservé sous le nom « %1 ».",
  es="La carpeta Qupil de Nextcloud contenía datos sin un archivo de clave utilizable («key.json»). Se conserva allí con el nombre «%1».",
  c="%1 = name of the old folder")
E("sync.folder_put_aside", en="The previous Qupil folder is kept in the Nextcloud under the name “%1”.",
  de="Der bisherige Qupil-Ordner bleibt in der Nextcloud unter dem Namen „%1“ erhalten.",
  fr="L’ancien dossier Qupil reste conservé dans le Nextcloud sous le nom « %1 ».",
  es="La carpeta anterior de Qupil se conserva en Nextcloud con el nombre «%1».", c="%1 = name of the old folder")
E("sync.folder_there", en="There is a Qupil folder in the Nextcloud after all – nothing was joined or uploaded. Please enter the password of that folder. If Qupil asks about the data, choose what is to happen with them.",
  de="In der Nextcloud gibt es doch schon einen Qupil-Ordner – es wurde nichts zusammengeführt und nichts hochgeladen. Bitte geben Sie das Passwort dieses Ordners ein. Fragt Qupil nach den Daten, wählen Sie aus, was mit ihnen geschehen soll.",
  fr="Il existe finalement déjà un dossier Qupil dans le Nextcloud – rien n’a été fusionné ni envoyé. Veuillez saisir le mot de passe de ce dossier. Si Qupil pose une question sur les données, choisissez ce qu’il faut en faire.",
  es="Al final sí hay una carpeta de Qupil en Nextcloud: no se ha combinado ni subido nada. Introduzca la contraseña de esa carpeta. Si Qupil pregunta por los datos, elija qué debe ocurrir con ellos.")
E("sync.replace_gone", en="The Qupil folder in the Nextcloud is no longer there – nothing was replaced or uploaded, your data stay as they are. It or its file “key.json” may have been renamed or deleted. If you set a password now, Qupil creates a new folder with the data of this device.",
  de="Der Qupil-Ordner in der Nextcloud ist nicht mehr da – es wurde nichts ersetzt und nichts hochgeladen, Ihre Daten bleiben, wie sie sind. Vielleicht wurde er oder seine Datei „key.json“ umbenannt oder gelöscht. Wenn Sie jetzt ein Passwort festlegen, legt Qupil einen neuen Ordner mit den Daten dieses Geräts an.",
  fr="Le dossier Qupil n’est plus dans le Nextcloud – rien n’a été remplacé ni envoyé, vos données restent telles quelles. Il a peut-être été renommé ou supprimé, lui ou son fichier « key.json ». Si vous définissez maintenant un mot de passe, Qupil crée un nouveau dossier avec les données de cet appareil.",
  es="La carpeta de Qupil ya no está en Nextcloud: no se ha reemplazado ni subido nada y sus datos siguen igual. Quizá se haya renombrado o eliminado, la carpeta o su archivo «key.json». Si ahora establece una contraseña, Qupil crea una carpeta nueva con los datos de este dispositivo.")
E("wifi.replace_empty", en="The other device holds no data yet – nothing was replaced, your data stay as they are.",
  de="Auf dem anderen Gerät liegen noch keine Daten – es wurde nichts ersetzt, Ihre Daten bleiben, wie sie sind.",
  fr="L’autre appareil ne contient encore aucune donnée – rien n’a été remplacé, vos données restent telles quelles.",
  es="El otro dispositivo aún no contiene datos: no se ha reemplazado nada y sus datos siguen igual.")
E("wifi.replace_failed", en="The other device’s data could not be loaded completely – nothing was replaced. Please try again while both devices are in the same Wi-Fi.",
  de="Die Daten des anderen Geräts ließen sich nicht vollständig laden – es wurde nichts ersetzt. Bitte noch einmal versuchen, wenn beide Geräte im selben WLAN sind.",
  fr="Les données de l’autre appareil n’ont pas pu être chargées entièrement – rien n’a été remplacé. Veuillez réessayer lorsque les deux appareils sont sur le même Wi-Fi.",
  es="No se pudieron cargar por completo los datos del otro dispositivo: no se ha reemplazado nada. Vuelva a intentarlo cuando ambos dispositivos estén en la misma red wifi.")
E("sync.replace_changed", en="Nothing was replaced: while the data were loading, something changed – the data, the decision or the connection. Your data stay as they are. If you replace again, what is new here is replaced too.",
  de="Es wurde nichts ersetzt: Während des Ladens hat sich etwas geändert – die Daten, die Entscheidung oder die Verbindung. Ihre Daten bleiben, wie sie sind. Ersetzen Sie noch einmal, wird auch das Neue hier ersetzt.",
  fr="Rien n’a été remplacé : pendant le chargement, quelque chose a changé – les données, la décision ou la connexion. Vos données restent telles quelles. Si vous remplacez à nouveau, ce qui est nouveau ici sera remplacé aussi.",
  es="No se ha reemplazado nada: mientras se cargaban los datos cambió algo (los datos, la decisión o la conexión). Sus datos siguen igual. Si reemplaza de nuevo, también se reemplazará lo nuevo de aquí.")
E("wifi.error.refused", en="On the other device it is still open how the data go together. Please decide there first.",
  de="Auf dem anderen Gerät ist noch offen, wie die Daten zusammenkommen. Bitte entscheiden Sie das zuerst dort.",
  fr="Sur l’autre appareil, la façon de réunir les données n’est pas encore décidée. Veuillez d’abord décider là-bas.",
  es="En el otro dispositivo aún no se ha decidido cómo se unen los datos. Decídalo primero allí.")
E("testmode.busy", en="A sync is running just now. Please try again in a moment.",
  de="Gerade läuft ein Abgleich. Bitte gleich noch einmal versuchen.",
  fr="Une synchronisation est en cours. Veuillez réessayer dans un instant.",
  es="Hay una sincronización en curso. Vuelva a intentarlo en un momento.")
E("testmode.error.title", en="Sample data not available", de="Testdaten nicht verfügbar",
  fr="Données d'essai indisponibles", es="Datos de prueba no disponibles")
E("testmode.error.open",
  en="The saved sample data could not be opened and was not deleted. You can reset the sample data deliberately. (%1)",
  de="Die gespeicherten Testdaten konnten nicht geöffnet werden und wurden nicht gelöscht. Sie können die Testdaten bewusst zurücksetzen. (%1)",
  fr="Les données d'essai enregistrées n'ont pas pu être ouvertes et n'ont pas été supprimées. Vous pouvez réinitialiser les données d'essai délibérément. (%1)",
  es="No se pudieron abrir los datos de prueba guardados y no se eliminaron. Puede restablecer los datos de prueba deliberadamente. (%1)",
  c="%1 = technical reason")
E("app.build_copied", en="Copied: Qupil %1", de="Kopiert: Qupil %1", fr="Copié : Qupil %1", es="Copiado: Qupil %1",
  c="%1 = version and commit")
E("setup.sync.title", en="Data from another device", de="Daten von einem anderen Gerät",
  fr="Données d’un autre appareil", es="Datos de otro dispositivo")
E("setup.sync.text",
  en="Qupil already runs on another device? Connect this one to the same Nextcloud or pair it over Wi-Fi.",
  de="Qupil läuft schon auf einem anderen Gerät? Verbinden Sie dieses Gerät mit derselben Nextcloud oder koppeln "
     "Sie es per WLAN.",
  fr="Qupil fonctionne déjà sur un autre appareil ? Connectez celui-ci au même Nextcloud ou associez-le en Wi-Fi.",
  es="¿Qupil ya funciona en otro dispositivo? Conecte este al mismo Nextcloud o vincúlelo por Wi-Fi.")
E("setup.sync.action", en="Connect this device", de="Dieses Gerät verbinden", fr="Connecter cet appareil",
  es="Conectar este dispositivo")

# ---------------------------------------------------------------- settings
E("settings.title", old="Settings - Qupil", en="Settings", fr="Paramètres", es="Ajustes",
  merged=["&Settings"])
E("settings.page.general", old="General", en="General", fr="Général", es="General")
E("settings.language", old="Language:", en="Language:", fr="Langue :", es="Idioma:")
E("settings.appearance", en="Appearance", de="Darstellung", fr="Apparence", es="Apariencia")
E("appearance.system", en="System", de="System", fr="Système", es="Sistema",
  c="Follow the light/dark setting of the operating system.")
E("appearance.light", en="Light", de="Hell", fr="Clair", es="Claro")
E("appearance.dark", en="Dark", de="Dunkel", fr="Sombre", es="Oscuro")
E("settings.birthday_reminder", old="Activate Birthday Reminder", en="Enable birthday reminders",
  fr="Activer les rappels d’anniversaire", es="Activar recordatorios de cumpleaños")
E("settings.lesson_end.enable", old="Notification at the end of lessons",
  en="Alert before the end of a lesson", fr="Alerte avant la fin du cours",
  es="Aviso antes del final de la clase")
E("settings.lesson_end.before", old="before the end of the lesson", en="before the end of the lesson",
  fr="avant la fin du cours", es="antes del final de la clase",
  c="Follows a number field with minutes: [3 min] [before the end of the lesson].")
E("settings.play_sound", old="Play Sound:", en="Play sound:", fr="Son à jouer :", es="Sonido:")
E("settings.volume", old="Volume:", en="Volume:", fr="Volume :", es="Volumen:")
E("settings.reminder_sound", old="Sound for the reminder tool", en="Reminder sound",
  fr="Son des rappels", es="Sonido de los recordatorios")
E("settings.save_for_all", old="Save notes / music pieces together for all students of the lesson",
  en="Save notes / pieces together for all students of a lesson",
  fr="Enregistrer les notes / morceaux pour tous les élèves du cours",
  es="Guardar notas / obras para todos los alumnos de la clase")
E("settings.recital_check", old="Concert Interval Check (Concert Candidates) considered:",
  en="The recital interval check (recital candidates) takes into account:",
  fr="Le contrôle de l’intervalle entre auditions (candidats) prend en compte :",
  es="La comprobación del intervalo entre audiciones (candidatos) tiene en cuenta:")
E("settings.recital_check.solo", old="Only Solo Recitals", en="Solo performances only",
  fr="Prestations en solo uniquement", es="Únicamente actuaciones solistas")
E("settings.recital_check.solo_ensemble", old="Solo Recitals and Ensemble Participation",
  en="Solo performances and ensemble participation",
  fr="Prestations en solo et participation à un ensemble",
  es="Actuaciones solistas y participación en un conjunto")
E("settings.colors", old="Colors", en="Colors", fr="Couleurs", es="Colores")
E("settings.colors.text", old="Text", en="Text", fr="Texte", es="Texto")
E("settings.colors.background", old="Background", en="Background", fr="Arrière-plan", es="Fondo")
E("settings.colors.hint",
  en="The main colour is used for buttons, selections and headings; the highlight marks what is happening now.",
  de="Die Hauptfarbe nutzen Schaltflächen, Auswahl und Überschriften; die Hervorhebung zeigt, was gerade läuft.",
  fr="La couleur principale sert aux boutons, aux sélections et aux titres ; la mise en évidence montre ce qui "
     "se passe maintenant.",
  es="El color principal se usa en botones, selecciones y títulos; el resaltado muestra lo que ocurre ahora.")
E("settings.colors.accent", en="Main colour", de="Hauptfarbe", fr="Couleur principale", es="Color principal")
E("settings.colors.highlight", en="Highlight", de="Hervorhebung", fr="Mise en évidence", es="Resaltado")
E("settings.colors.mark", en="Marking in notes", de="Markierung in Notizen", fr="Marquage dans les notes",
  es="Marcado en las notas", c="Colour of marked text in lesson notes.")
E("settings.colors.custom", en="Your own colour", de="Eigene Farbe", fr="Couleur personnalisée", es="Color propio")
E("settings.colors.reset", en="Default colours", de="Standardfarben", fr="Couleurs par défaut",
  es="Colores predeterminados")
E("settings.limit_notes", old="Limit the number of displayed lesson notes    ",
  en="Limit the number of lesson notes shown", fr="Limiter le nombre de notes de cours affichées",
  es="Limitar el número de notas de clase mostradas")
E("settings.limit_notes.count", old="Number of displayed lesson notes:",
  en="Number of lesson notes shown:", fr="Nombre de notes de cours affichées :",
  es="Número de notas de clase mostradas:")
E("settings.limit_pieces", old="Limit the number of displayed music pieces   ",
  en="Limit the number of pieces shown", fr="Limiter le nombre de morceaux affichés",
  es="Limitar el número de obras mostradas")
E("settings.limit_pieces.count", old="Number of displayed music pieces:", en="Number of pieces shown:",
  fr="Nombre de morceaux affichés :", es="Número de obras mostradas:")
E("settings.locations", old="Lesson Locations", en="Lesson locations", fr="Lieux de cours",
  es="Lugares de clase")
E("settings.sizes", old="Sizes", en="Sizes", fr="Tailles", es="Tamaños")
E("settings.genres", old="Music Styles", en="Styles", fr="Styles", es="Estilos")
E("settings.genre_label", old="Style:", en="Style:", fr="Style :", es="Estilo:")
E("settings.event_duration", old="Calculate total playing time of events",
  en="Calculate the total duration of events", fr="Calculer la durée totale des événements",
  es="Calcular la duración total de los eventos")
E("settings.event.moderation", old="Total time for moderation:",
  en="Total time for introduction and closing remarks:", fr="Durée totale de présentation :",
  es="Tiempo total de presentación:")
E("settings.event.changeover", old="Break between each music piece:", en="Changeover time between pieces:",
  fr="Temps de changement entre les morceaux :", es="Tiempo de cambio entre obras:")
E("settings.select_sound", old="Select Sound File", en="Select sound file", fr="Choisir un fichier son",
  es="Seleccionar archivo de sonido")
E("settings.filter_sound", old="Sound Files (*.wav *.ogg *.mp3)",
  en="Sound files (*.wav *.mp3 *.m4a)", de="Klangdateien (*.wav *.mp3 *.m4a)",
  fr="Fichiers audio (*.wav *.mp3 *.m4a)", es="Archivos de audio (*.wav *.mp3 *.m4a)",
  c="File dialog filter. Keep the pattern in parentheses unchanged.",
  note="Dateimuster ohne OGG (iOS spielt OGG nicht zuverlässig), dafür M4A")
E("language.system", en="System language", de="Systemsprache", fr="Langue du système",
  es="Idioma del sistema")
E("language.en", old="English", en="English", fr="Anglais", es="Inglés")
E("language.de", old="German", en="German", fr="Allemand", es="Alemán")
E("language.fr", en="French", de="Französisch", fr="Français", es="Francés")
E("language.es", en="Spanish", de="Spanisch", fr="Espagnol", es="Español")

# ---------------------------------------------------------------- "More" page and notifications (new)
E("more.manage", en="Management", de="Verwaltung", fr="Gestion", es="Gestión")
E("more.reports", en="Reports", de="Auswertungen", fr="Rapports", es="Informes")
E("more.documents", en="Documents (share or print as PDF)", de="Dokumente (PDF teilen oder drucken)",
  fr="Documents (partager ou imprimer en PDF)", es="Documentos (compartir o imprimir en PDF)")
E("more.data", en="Data", de="Daten", fr="Données", es="Datos")
E("more.lent_count", src="%n on loan",
  en=["%n on loan", "%n on loan"], de=["%n verliehen", "%n verliehen"],
  fr=["%n prêtée", "%n prêtées"], es=["%n prestada", "%n prestadas"],
  c="Number of sheet music items currently lent out.")
E("more.active_count", src="%n active",
  en=["%n active", "%n active"], de=["%n aktiv", "%n aktiv"],
  fr=["%n actif", "%n actifs"], es=["%n activo", "%n activos"],
  c="Number of active reminders.")
E("notify.lesson_end", src="Lesson ends in %n minute(s)",
  en=["Lesson ends in %n minute", "Lesson ends in %n minutes"],
  de=["Unterricht endet in %n Minute", "Unterricht endet in %n Minuten"],
  fr=["Le cours se termine dans %n minute", "Le cours se termine dans %n minutes"],
  es=["La clase termina en %n minuto", "La clase termina en %n minutos"],
  c="System notification before the end of a lesson.")
E("notify.permission",
  en="Allow notifications so that Qupil can remind you even when the app is closed.",
  de="Erlauben Sie Mitteilungen, damit Qupil Sie auch bei geschlossener App erinnern kann.",
  fr="Autorisez les notifications pour que Qupil puisse vous prévenir même lorsque l’application est fermée.",
  es="Permita las notificaciones para que Qupil pueda avisarle aunque la app esté cerrada.")

E("notify.channel.lesson_end", en="End of lesson", de="Unterrichtsende", fr="Fin du cours", es="Fin de la clase",
  c="Name of the notification category in the system settings (Android).")
E("notify.denied",
  en="Notifications for Qupil are turned off, so there is no alert while Qupil is closed.",
  de="Mitteilungen für Qupil sind ausgeschaltet. Bei geschlossener App gibt es deshalb keine Erinnerung.",
  fr="Les notifications de Qupil sont désactivées : aucune alerte lorsque Qupil est fermé.",
  es="Las notificaciones de Qupil están desactivadas, así que no hay aviso con Qupil cerrado.")
E("notify.exact_alarms",
  en="For the alert to come on time, allow Qupil to set alarms and reminders.",
  de="Damit die Erinnerung pünktlich kommt, erlauben Sie Qupil „Wecker und Erinnerungen“.",
  fr="Pour que l’alerte arrive à l’heure, autorisez Qupil à définir des alarmes et des rappels.",
  es="Para que el aviso llegue puntual, permita a Qupil programar alarmas y recordatorios.",
  c="Android 12+: the special permission 'Alarms & reminders'.")
E("notify.allow", en="Allow", de="Erlauben", fr="Autoriser", es="Permitir")
E("notify.open_settings", en="Open settings", de="Einstellungen öffnen", fr="Ouvrir les réglages",
  es="Abrir ajustes")
E("settings.lesson_end.hint_mobile", en="A notification with sound, also when Qupil is closed.",
  de="Eine Mitteilung mit Klang, auch wenn Qupil geschlossen ist.",
  fr="Une notification avec un son, même lorsque Qupil est fermé.",
  es="Una notificación con sonido, también con Qupil cerrado.")
E("settings.sound.default_name", en="Ahem (default)", de="Ähem (Standard)", fr="Hum (par défaut)",
  es="Ejem (predeterminado)", c="The sound of Qupil 1.x: someone clearing their throat.")
E("settings.sound.reminder_default", en="Ping (default)", de="Pling (Standard)", fr="Ding (par défaut)",
  es="Ding (predeterminado)", c="The reminder sound of Qupil 1.x: a short bright ping.")
E("settings.reminder_sound.hint",
  en="Plays when a reminder with sound appears: when Qupil starts or when a lesson starts.",
  de="Erklingt, wenn eine Erinnerung mit Klang erscheint: beim Start von Qupil oder zu Beginn eines Unterrichts.",
  fr="Retentit quand un rappel avec son apparaît : au démarrage de Qupil ou au début d’un cours.",
  es="Suena cuando aparece un recordatorio con sonido: al iniciar Qupil o al comenzar una clase.")
E("settings.sound.use_default", en="Default sound", de="Standardklang", fr="Son par défaut",
  es="Sonido predeterminado", c="Button: go back to the sound that comes with Qupil.")
E("settings.sound.test", en="Listen", de="Anhören", fr="Écouter", es="Escuchar")
E("settings.volume.system", en="The %1 sets the volume: %2. If the %1 is muted or a Focus is on, the sound stays off.",
  de="Die Lautstärke stellt das %1 ein: %2. Ist das %1 stumm geschaltet oder ein Fokus an, bleibt der Klang aus.",
  fr="Le volume est réglé par l’%1 : %2. Si l’%1 est en silencieux ou si un mode de concentration est activé, le son reste coupé.",
  es="El volumen lo ajusta el %1: %2. Si el %1 está en silencio o hay un modo de concentración activo, el sonido no suena.",
  c="iPad/iPhone settings, instead of the volume slider; %1 = iPad or iPhone, %2 = settings.volume.path_ipad/_iphone (shown bold)")
E("settings.volume.path_ipad", en="Settings › Sounds › Ringtone and Alerts",
  de="Einstellungen › Töne › Klingel- und Hinweistöne",
  fr="Réglages › Sons › Sonnerie et alertes", es="Ajustes › Sonidos › Tono y avisos",
  c="Path to the iPad's own setting for the volume of notifications; use the names iPadOS shows")
E("settings.volume.path_iphone", en="Settings › Sounds & Haptics › Ringtone and Alerts",
  de="Einstellungen › Töne & Haptik › Klingel- und Hinweistöne",
  fr="Réglages › Sons et vibrations › Sonnerie et alertes", es="Ajustes › Sonidos y vibraciones › Tono y avisos",
  c="Path to the iPhone's own setting for the volume of notifications; use the names iOS shows")
E("settings.volume.listen", en="▷ plays the sound as loud as it will come.",
  de="▷ spielt den Klang so laut, wie er nachher kommt.",
  fr="▷ joue le son aussi fort qu’il retentira ensuite.", es="▷ reproduce el sonido tan alto como sonará después.",
  c="Below settings.volume.system: the play button sounds like the real alert")
E("settings.sound.hint", en="Your own sound: WAV, MP3 or M4A. Longer sounds stop after 10 seconds.",
  de="Eigener Klang: WAV, MP3 oder M4A. Längere Klänge enden nach 10 Sekunden.",
  fr="Votre propre son : WAV, MP3 ou M4A. Les sons plus longs s’arrêtent après 10 secondes.",
  es="Sonido propio: WAV, MP3 o M4A. Los sonidos más largos se cortan a los 10 segundos.")
E("settings.sound.error", en="This file cannot be played. Please choose a WAV, MP3 or M4A file.",
  de="Diese Datei lässt sich nicht abspielen. Bitte wählen Sie eine WAV-, MP3- oder M4A-Datei.",
  fr="Impossible de lire ce fichier. Veuillez choisir un fichier WAV, MP3 ou M4A.",
  es="No se puede reproducir este archivo. Elija un archivo WAV, MP3 o M4A.")

# ---------------------------------------------------------------- default list entries
E("defaults.genre.song", old="Tune", pick="Lied", en="Song", fr="Chanson", es="Canción",
  c="Default music style created on first start; users can rename it.")
E("defaults.genre.baroque", old="Baroque", en="Baroque", fr="Baroque", es="Barroco")
E("defaults.genre.classical", old="Classical", en="Classical", fr="Classique", es="Clásico")
E("defaults.genre.romantic", old="Romantic", en="Romantic", fr="Romantique", es="Romántico")
E("defaults.genre.modern", old="Modernism", en="Modern", fr="Moderne", es="Moderno")
E("defaults.genre.new_music", old="New music", en="Contemporary", fr="Musique contemporaine",
  es="Música contemporánea")
E("defaults.genre.musical", old="Musical", en="Musical", fr="Comédie musicale", es="Musical")
E("defaults.genre.jazz", old="Jazz", en="Jazz", fr="Jazz", es="Jazz")
E("defaults.genre.rock", old="Rock", en="Rock", fr="Rock", es="Rock")
E("defaults.genre.pop", old="Pop", en="Pop", fr="Pop", es="Pop")
E("defaults.genre.irish_folk", old="Irish Folk", en="Irish folk", fr="Musique irlandaise",
  es="Folk irlandés")
E("defaults.location.room20", old="Room 20", en="Room 20", fr="Salle 20", es="Aula 20",
  c="Default lesson location created on first start; users can rename it.")
E("defaults.location.room16", old="Room 16", en="Room 16", fr="Salle 16", es="Aula 16")
E("defaults.location.auditorium", old="Auditorium", en="Auditorium", fr="Auditorium", es="Auditorio")
E("defaults.instrument.violin", old="Violin", en="Violin", fr="Violon", es="Violín",
  c="Default instrument created on first start; users can rename it.")
E("defaults.instrument.viola", old="Viola", en="Viola", fr="Alto", es="Viola")
E("defaults.instrument.cello", old="Cello", en="Cello", fr="Violoncelle", es="Violonchelo")
E("defaults.instrument.double_bass", old="Double Bass", en="Double bass", fr="Contrebasse",
  es="Contrabajo")

# ---------------------------------------------------------------- about
E("about.title", old="About Qupil ", en="About Qupil", fr="À propos de Qupil", es="Acerca de Qupil")
E("about.tab.about", old="About", en="About", fr="À propos", es="Acerca de")
E("about.tab.project", old="Project", en="Project", fr="Projet", es="Proyecto")
E("about.tab.translation", old="Translation", en="Translation", fr="Traduction", es="Traducción")
E("about.tab.license", old="License", en="License", fr="Licence", es="Licencia")
E("about.version", en="Version %1", de="Version %1", fr="Version %1", es="Versión %1", c="%1 = version")
E("about.website", en="Website", de="Website", fr="Site web", es="Sitio web")
E("about.author", en="Author", de="Autor", fr="Auteur", es="Autor")
E("about.source", en="Source code", de="Quellcode", fr="Code source", es="Código fuente")
E("about.license.show", en="License text", de="Lizenztext", fr="Texte de la licence", es="Texto de la licencia")
E("about.license.summary",
  en="Qupil is free software: you can redistribute it and/or modify it under the terms of the GNU General Public "
     "License, version 3 or (at your option) any later version. An additional permission allows distribution "
     "through app stores as long as the complete source code stays freely available. Qupil comes without any "
     "warranty.",
  de="Qupil ist freie Software: Sie können es unter den Bedingungen der GNU General Public License, Version 3 oder "
     "(nach Ihrer Wahl) jeder späteren Version, weitergeben und verändern. Eine zusätzliche Erlaubnis gestattet die "
     "Verbreitung über App-Stores, solange der vollständige Quellcode frei verfügbar bleibt. Qupil wird ohne jede "
     "Gewährleistung bereitgestellt.",
  fr="Qupil est un logiciel libre : vous pouvez le redistribuer et/ou le modifier selon les termes de la GNU "
     "General Public License, version 3 ou (à votre choix) toute version ultérieure. Une autorisation "
     "supplémentaire permet la distribution via les magasins d’applications, à condition que le code source "
     "complet reste librement disponible. Qupil est fourni sans aucune garantie.",
  es="Qupil es software libre: puede redistribuirlo y/o modificarlo según los términos de la GNU General Public "
     "License, versión 3 o (a su elección) cualquier versión posterior. Un permiso adicional permite distribuirlo "
     "a través de tiendas de aplicaciones, siempre que el código fuente completo siga disponible libremente. "
     "Qupil se ofrece sin ninguna garantía.")
E("about.components",
  en="Qupil uses Qt (GNU LGPL 3.0), the Figtree font (SIL Open Font License 1.1) and Monocypher (CC0 / BSD 2-Clause).",
  de="Qupil verwendet Qt (GNU LGPL 3.0), die Schrift Figtree (SIL Open Font License 1.1) und Monocypher "
     "(CC0 / BSD 2-Clause).",
  fr="Qupil utilise Qt (GNU LGPL 3.0), la police Figtree (SIL Open Font License 1.1) et Monocypher "
     "(CC0 / BSD 2-Clause).",
  es="Qupil utiliza Qt (GNU LGPL 3.0), la fuente Figtree (SIL Open Font License 1.1) y Monocypher "
     "(CC0 / BSD 2-Clause).")
E("about.features", old="__HTML_FEATURES__",
  de="- Verwaltung von Unterrichts- und Schülerdaten\n- Veranstaltungsmanager\n- Metronom, Stimmgerät\n- Notenbibliothek",
  en="- Student and lesson management\n- Event manager\n- Metronome, tuner\n- Sheet music library",
  fr="- Gestion des élèves et des cours\n- Gestionnaire d’événements\n- Métronome, accordeur\n- Bibliothèque de partitions",
  es="- Gestión de alumnos y clases\n- Gestor de eventos\n- Metrónomo, afinador\n- Biblioteca de partituras",
  note="Aus dem HTML-Text des Designers extrahiert")
E("about.project", old="__HTML_PROJECT__", de="Projekt-Website: %1\nAutor: %2",
  en="Project website: %1\nAuthor: %2", fr="Site du projet : %1\nAuteur : %2",
  es="Sitio web del proyecto: %1\nAutor: %2", c="%1 = website URL, %2 = author name and e-mail",
  note="Aus dem HTML-Text extrahiert, Website und Autor als Platzhalter")
E("about.translation_help", old="__HTML_TRANSLATION__",
  de="Wenn Sie bei der Übersetzung von Qupil helfen möchten, kontaktieren Sie bitte den Autor via %1",
  en="If you would like to help translate Qupil, please contact the author at %1.",
  fr="Si vous souhaitez aider à traduire Qupil, contactez l’auteur à l’adresse %1.",
  es="Si desea ayudar a traducir Qupil, póngase en contacto con el autor en %1.",
  c="%1 = contact e-mail address",
  note="Aus dem HTML-Text extrahiert, E-Mail als Platzhalter; die Liste der Übersetzer erzeugt Qupil 2 selbst")

# --- "Try the new idea": a trial of the proposal "tasks, lesson, history" for the test team
# (Settings; invented students, nothing is stored). The texts go once the idea is decided.
E("idea.settings.section", en="For the test team", de="Für das Testteam", fr="Pour l’équipe de test", es="Para el equipo de prueba")
E("idea.title", en="Try the new idea", de="Neue Idee ausprobieren", fr="Essayer la nouvelle idée", es="Probar la nueva idea")
E("idea.intro.head", en="A trial, not the real thing", de="Ein Probierstand, nicht das echte Qupil",
  fr="Un essai, pas le vrai Qupil", es="Una prueba, no el Qupil real")
E("idea.intro.text",
  en="Tasks, lesson, history: this is how notes, plan and tasks could work together. The students here are invented. Nothing is stored, nothing reaches your real data, and everything starts afresh when you leave this page.",
  de="Aufgaben, Stunde, Verlauf: So könnten Notiz, Planung und Aufgaben zusammenspielen. Die Schüler hier sind erfunden. Nichts wird gespeichert, nichts berührt Ihre echten Daten, und alles beginnt von vorn, wenn Sie diese Seite verlassen.",
  fr="Devoirs, cours, historique : voici comment notes, préparation et devoirs pourraient fonctionner ensemble. Les élèves sont inventés. Rien n’est enregistré, rien ne touche à vos vraies données, et tout recommence quand vous quittez cette page.",
  es="Tareas, clase, historial: así podrían funcionar juntas las notas, la planificación y las tareas. Los alumnos son inventados. No se guarda nada, nada toca sus datos reales y todo empieza de nuevo al salir de esta página.")
E("idea.students", en="Invented students", de="Erfundene Schüler", fr="Élèves inventés", es="Alumnos inventados")
E("idea.student.jonas", en="15 years · large pieces over weeks · reads along in the app",
  de="15 Jahre · große Stücke über Wochen · liest in der App mit",
  fr="15 ans · grandes pièces sur des semaines · suit dans l’application",
  es="15 años · obras grandes durante semanas · sigue en la aplicación")
E("idea.student.mia", en="7 years · many small tasks · reads along in the app",
  de="7 Jahre · viele kleine Aufgaben · liest in der App mit",
  fr="7 ans · beaucoup de petits devoirs · suit dans l’application",
  es="7 años · muchas tareas pequeñas · sigue en la aplicación")
E("idea.student.paul", en="11 years · notes only, as today", de="11 Jahre · nur Notizen, wie heute",
  fr="11 ans · seulement des notes, comme aujourd’hui", es="11 años · solo notas, como hoy")
E("idea.setting", en="Setting", de="Einstellung", fr="Réglage", es="Ajuste")
E("idea.use_tasks", en="Use tasks", de="Aufgaben verwenden", fr="Utiliser les devoirs", es="Usar tareas")
E("idea.use_tasks.hint",
  en="Off: a lesson is just its note, as today. Students who already have tasks or read along in the app keep them.",
  de="Aus: Eine Stunde ist nur ihre Notiz, wie heute. Schüler, die schon Aufgaben haben oder in der App mitlesen, behalten sie.",
  fr="Désactivé : un cours n’est que sa note, comme aujourd’hui. Les élèves qui ont déjà des devoirs ou suivent dans l’application les gardent.",
  es="Desactivado: una clase es solo su nota, como hoy. Los alumnos que ya tienen tareas o siguen en la aplicación las conservan.")
E("idea.reset", en="Start afresh", de="Von vorn beginnen", fr="Recommencer", es="Empezar de nuevo")
E("idea.today", en="today", de="heute", fr="aujourd’hui", es="hoy")
E("idea.new", en="new", de="neu", fr="nouveau", es="nuevo", c="Small badge at a new task or point")
E("idea.done", en="done", de="geschafft", fr="réussi", es="logrado", c="A whole task is done (ticked in the lesson)")
E("idea.practised", en="practised", de="geübt", fr="travaillé", es="practicado",
  c="Before the small bars of the last weeks (how much was practised)")
E("idea.points_open", src="%n point(s) open", en=["%n point open", "%n points open"], de=["%n Punkt offen", "%n Punkte offen"],
  fr=["%n point ouvert", "%n points ouverts"], es=["%n punto abierto", "%n puntos abiertos"])
E("practice.lesson.complete", en="Finish lesson", de="Stunde abschließen",
  fr="Terminer le cours", es="Finalizar la clase")
E("practice.lesson.complete.confirm",
  en="The current state of the tasks and points will be kept in the lesson history. Later changes do not change this entry.",
  de="Der aktuelle Stand der Aufgaben und Punkte wird im Unterrichtsverlauf festgehalten. Spätere Änderungen ändern diesen Eintrag nicht.",
  fr="L’état actuel des devoirs et des points est conservé dans l’historique des cours. Les modifications ultérieures ne changent pas cette entrée.",
  es="El estado actual de las tareas y puntos se guarda en el historial de clases. Los cambios posteriores no modifican esta entrada.")
E("practice.lesson.complete.short", en="Finish", de="Abschließen", fr="Terminer", es="Finalizar")
E("practice.lesson.title", en="Lesson", de="Stunde", fr="Cours", es="Clase")
E("practice.fab.lesson", en="Lesson", de="Stunde", fr="Cours", es="Clase")
E("practice.prepare", en="Prepare", de="Vorbereiten", fr="Préparer", es="Preparar")
E("practice.lesson.close_failed", en="The lesson could not be finished. What you entered is saved.",
  de="Die Stunde konnte nicht abgeschlossen werden. Das Eingetragene ist gespeichert.",
  fr="Le cours n’a pas pu être terminé. Ce que vous avez saisi est enregistré.",
  es="No se pudo finalizar la clase. Lo introducido está guardado.")
E("practice.lesson.save_failed", en="The tasks could not be saved.", de="Die Aufgaben konnten nicht gespeichert werden.",
  fr="Les devoirs n’ont pas pu être enregistrés.", es="No se pudieron guardar las tareas.")
E("practice.since", en="Practice phase since %1", de="Übephase seit %1", fr="Phase d’exercice depuis le %1",
  es="Fase de práctica desde %1", c="%1 = day of the lesson")
E("practice.task.menu", en="Actions: %1", de="Aktionen: %1", fr="Actions : %1", es="Acciones: %1", c="%1 = task")
E("practice.points_done", src="%n point(s) done", en=["%n point done", "%n points done"], de=["%n Punkt erledigt", "%n Punkte erledigt"],
  fr=["%n point fait", "%n points faits"], es=["%n punto hecho", "%n puntos hechos"])
E("practice.points_unchanged", src="%n point(s) unchanged", en=["%n point unchanged", "%n points unchanged"],
  de=["%n Punkt unverändert", "%n Punkte unverändert"], fr=["%n point inchangé", "%n points inchangés"],
  es=["%n punto sin cambios", "%n puntos sin cambios"])
E("practice.fb.practised", en="practised: %1", de="geübt: %1", fr="travaillé : %1", es="practicado: %1", c="%1 = level")
E("practice.fb.works", en="works: %1", de="klappt: %1", fr="ça marche : %1", es="sale: %1", c="%1 = level")
E("practice.fb.practised.short", en="practised", de="geübt", fr="travaillé", es="practicado")
E("practice.fb.works.short", en="works", de="klappt", fr="ça marche", es="sale")
E("task.practiced.4", en="not at all", de="gar nicht", fr="pas du tout", es="nada")
E("practice.days", src="Practised on %n days", en=["Practised on %n day", "Practised on %n days"],
  de=["An %n Tag geübt", "An %n Tagen geübt"], fr=["A travaillé %n jour", "A travaillé %n jours"],
  es=["Ha practicado %n día", "Ha practicado %n días"])
E("practice.days.list", en="%1 · since the lesson on %2", de="%1 · seit der Stunde am %2",
  fr="%1 · depuis le cours du %2", es="%1 · desde la clase del %2", c="%1 = weekdays, %2 = date")
E("practice.feedback.waiting", en="%1’s feedback on this practice phase is still to come",
  de="%1s Rückmeldung zu dieser Übephase steht noch aus", fr="Le retour de %1 sur cette phase d’exercice est encore attendu",
  es="La respuesta de %1 sobre esta fase de práctica aún no ha llegado", c="%1 = first name")
E("practice.conflict.hint", en="Two devices finished this lesson differently. Choose which version counts.",
  de="Zwei Geräte haben diese Stunde unterschiedlich abgeschlossen. Wählen Sie, welche Fassung gilt.",
  fr="Deux appareils ont terminé ce cours différemment. Choisissez la version valable.",
  es="Dos dispositivos finalizaron esta clase de forma distinta. Elige qué versión vale.")
E("practice.conflict.choose", en="Choose", de="Auswählen", fr="Choisir", es="Elegir")
E("practice.conflict.read_only", en="Two devices finished this lesson differently. The lesson has ended: the version can no longer be chosen here.",
  de="Zwei Geräte haben diese Stunde unterschiedlich abgeschlossen. Der Unterricht ist beendet: die Fassung lässt sich hier nicht mehr wählen.",
  fr="Deux appareils ont terminé ce cours différemment. Le cours est terminé : la version ne peut plus être choisie ici.",
  es="Dos dispositivos finalizaron esta clase de forma distinta. La clase ha terminado: aquí ya no se puede elegir la versión.")
E("practice.conflict.title", en="Which version counts?", de="Welche Fassung gilt?", fr="Quelle version est valable ?",
  es="¿Qué versión vale?")
E("practice.conflict.explain", en="Until you choose, the student sees the last state both versions agree on. Nothing is deleted.",
  de="Bis Sie wählen, sieht der Schüler den letzten Stand, in dem beide Fassungen übereinstimmen. Nichts wird gelöscht.",
  fr="Jusqu’à votre choix, l’élève voit le dernier état commun aux deux versions. Rien n’est supprimé.",
  es="Hasta que elijas, el alumno ve el último estado en que coinciden ambas versiones. No se borra nada.")
E("practice.conflict.version", en="Version %1 · %2", de="Fassung %1 · %2", fr="Version %1 · %2", es="Versión %1 · %2",
  c="%1 = number, %2 = day")
E("practice.conflict.take", en="Use this version", de="Diese Fassung verwenden", fr="Utiliser cette version",
  es="Usar esta versión")
E("practice.correct", en="Correct", de="Korrigieren", fr="Corriger", es="Corregir")
E("practice.correct.title", en="Correct the lesson", de="Stunde korrigieren", fr="Corriger le cours", es="Corregir la clase")
E("practice.correct.save", en="Save correction", de="Korrektur speichern", fr="Enregistrer la correction",
  es="Guardar corrección")
E("practice.correct.hint",
  en="Typos are put right at the task itself. Here you mark what was really given in this lesson but not entered. The version before stays visible.",
  de="Tippfehler korrigieren Sie direkt an der Aufgabe. Hier markieren Sie, was in dieser Stunde wirklich aufgegeben, aber nicht eingetragen wurde. Die Fassung vorher bleibt sichtbar.",
  fr="Les fautes de frappe se corrigent dans le devoir lui-même. Ici, vous marquez ce qui a vraiment été donné dans ce cours sans être saisi. La version d’avant reste visible.",
  es="Las erratas se corrigen en la propia tarea. Aquí marcas lo que de verdad se puso en esta clase pero no se anotó. La versión anterior sigue visible.")
E("practice.correct.forgotten", en="Really given, not entered", de="Wirklich aufgegeben, nicht eingetragen",
  fr="Vraiment donné, non saisi", es="Realmente puesto, no anotado")
E("practice.correct.nothing", en="Nothing changed: no correction needed.", de="Nichts geändert: keine Korrektur nötig.",
  fr="Rien n’a changé : aucune correction nécessaire.", es="Nada ha cambiado: no hace falta corregir.")
E("practice.corrected", en="corrected", de="korrigiert", fr="corrigé", es="corregida")
E("practice.corrected_on", en="corrected on %1", de="korrigiert am %1", fr="corrigé le %1", es="corregido el %1",
  c="%1 = day")
E("practice.original.show", en="See the version before the correction", de="Fassung vor der Korrektur ansehen",
  fr="Voir la version avant la correction", es="Ver la versión antes de la corrección")
E("practice.original.hide", en="Back to the corrected version", de="Zurück zur korrigierten Fassung",
  fr="Revenir à la version corrigée", es="Volver a la versión corregida")
E("practice.original.shown", en="Version before the correction", de="Fassung vor der Korrektur",
  fr="Version avant la correction", es="Versión antes de la corrección")
E("practice.delete.title", en="Delete the task?", de="Aufgabe löschen?", fr="Supprimer le devoir ?", es="¿Borrar la tarea?")
E("practice.delete.text", en="“%1” is deleted. Lessons already finished keep it in the history.",
  de="„%1“ wird gelöscht. Abgeschlossene Stunden behalten sie im Verlauf.",
  fr="« %1 » est supprimé. Les cours déjà terminés le gardent dans l’historique.",
  es="Se borra «%1». Las clases ya finalizadas la conservan en el historial.", c="%1 = task")
E("practice.finish", en="Finished", de="Geschafft", fr="Réussi", es="Conseguido")
E("practice.finished_on", en="finished on %1", de="geschafft am %1", fr="réussi le %1", es="conseguido el %1", c="%1 = day")
E("practice.start", en="Start", de="Beginnen", fr="Commencer", es="Empezar")
E("practice.group.planned", en="Planned", de="Geplant", fr="Prévus", es="Previstas")
E("practice.group.paused", en="Paused", de="Pausiert", fr="En pause", es="En pausa")
E("practice.group.finished", en="Finished", de="Geschafft", fr="Réussis", es="Conseguidas")
E("practice.pause", en="Pause", de="Pausieren", fr="Mettre en pause", es="Pausar")
E("practice.pause.hint", en="Nothing resumes by itself: when the day has come, the task card reminds you.",
  de="Nichts geht von allein weiter: Ist der Tag erreicht, erinnert die Aufgabenkarte daran.",
  fr="Rien ne reprend tout seul : le jour venu, la carte des devoirs vous le rappelle.",
  es="Nada se reanuda solo: llegado el día, la tarjeta de tareas te lo recuerda.")
E("practice.pause.2w", en="2 weeks", de="2 Wochen", fr="2 semaines", es="2 semanas")
E("practice.pause.4w", en="4 weeks", de="4 Wochen", fr="4 semaines", es="4 semanas")
E("practice.pause.day", en="Date", de="Datum", fr="Date", es="Fecha")
E("practice.pause.open", en="open", de="offen", fr="ouvert", es="abierto")
E("practice.pause.over", en="%1: the pause is over", de="%1: Pause vorbei", fr="%1 : la pause est finie",
  es="%1: la pausa ha terminado", c="%1 = task")
E("practice.history.fold", en="Fold: %1", de="Einklappen: %1", fr="Replier : %1", es="Plegar: %1", c="%1 = day")
E("practice.history.unfold", en="Unfold: %1", de="Aufklappen: %1", fr="Déplier : %1", es="Desplegar: %1", c="%1 = day")
E("practice.history.lesson", en="Lesson", de="Stunde", fr="Cours", es="Clase")
E("practice.history.resting", en="without tasks – task management rested", de="ohne Aufgaben – die Aufgabenführung ruhte",
  fr="sans devoirs – le suivi des devoirs était suspendu", es="sin tareas – el seguimiento de tareas estaba en pausa")
E("practice.history.older", src="%n older lesson(s)", en=["%n older lesson", "%n older lessons"],
  de=["%n ältere Stunde", "%n ältere Stunden"], fr=["%n cours plus ancien", "%n cours plus anciens"],
  es=["%n clase anterior", "%n clases anteriores"])
E("practice.kind.new", en="new", de="neu", fr="nouveau", es="nueva")
E("practice.kind.on", en="goes on", de="geht weiter", fr="continue", es="sigue")
E("practice.kind.done", en="finished", de="geschafft", fr="réussi", es="conseguida")
E("practice.kind.paused", en="paused", de="pausiert", fr="en pause", es="en pausa")
E("practice.kind.paused_until", en="paused until about %1", de="pausiert bis etwa %1", fr="en pause jusque vers le %1",
  es="en pausa hasta aprox. %1", c="%1 = day")
E("practice.kind.resumed", en="resumed", de="wieder aufgenommen", fr="reprise", es="retomada")
E("practice.change.done", en="done: %1", de="erledigt: %1", fr="fait : %1", es="hecho: %1", c="%1 = point")
E("practice.change.new", en="newly given: %1", de="neu aufgegeben: %1", fr="nouvellement donné : %1", es="nuevo: %1",
  c="%1 = point")
E("practice.change.done.short", en="done", de="erledigt", fr="fait", es="hecho")
E("practice.change.new.short", en="newly given", de="neu aufgegeben", fr="nouveau", es="nuevo")
E("practice.summary.new", en="New", de="Neu", fr="Nouveau", es="Nuevo")
E("practice.summary.on", en="Goes on", de="Geht weiter", fr="Continue", es="Sigue")
E("practice.summary.finished", en="Finished", de="Geschafft", fr="Réussi", es="Conseguido")
E("practice.summary.paused", en="Paused", de="Pausiert", fr="En pause", es="En pausa")
E("practice.summary.resumed", en="Resumed", de="Wieder aufgenommen", fr="Repris", es="Retomado")
E("practice.summary.feedback", en="Feedback", de="Rückmeldung", fr="Retour", es="Respuesta")
E("practice.summary.added", src="+%n point(s)", en=["+%n point", "+%n points"], de=["+%n Punkt", "+%n Punkte"],
  fr=["+%n point", "+%n points"], es=["+%n punto", "+%n puntos"])
E("practice.summary.done", src="%n done", en=["%n done", "%n done"], de=["%n erledigt", "%n erledigt"],
  fr=["%n fait", "%n faits"], es=["%n hecho", "%n hechos"])
E("practice.note.heading", en="Note of the lesson", de="Notiz der Stunde", fr="Note du cours", es="Nota de la clase")
E("practice.use_tasks", en="Use tasks", de="Aufgaben verwenden", fr="Utiliser les devoirs", es="Usar tareas")
E("practice.use_tasks.hint", en="Off: this lesson keeps plain notes", de="Aus: dieser Unterricht bleibt bei Notizen",
  fr="Désactivé : ce cours garde de simples notes", es="Desactivado: esta clase sigue con notas")
E("practice.use_tasks.coupled", en="The student reads along in the app: tasks stay on",
  de="Der Schüler liest in der App mit: Aufgaben bleiben an",
  fr="L’élève suit dans l’appli : les devoirs restent activés", es="El alumno lo sigue en la app: las tareas siguen activas")
E("practice.unclosed", en="Lesson of %1 saved, not finished yet", de="Stunde vom %1 gespeichert, noch nicht abgeschlossen",
  fr="Cours du %1 enregistré, pas encore terminé", es="Clase del %1 guardada, aún sin finalizar", c="%1 = day")
E("practice.unclosed.close", en="Finish the saved lesson", de="Gespeicherte Stunde abschließen",
  fr="Terminer le cours enregistré", es="Finalizar la clase guardada")
E("format.private", en="Mark as only for me", de="Stelle nur für mich", fr="Passage pour moi seul", es="Parte solo para mí")
E("note.only_for_me", en="Only for me", de="Nur für mich", fr="Pour moi seul", es="Solo para mí")
E("note.only_for_me.hint", en="Never in the student’s app, a message or the PDF. Single words: mark them and tap the lock.",
  de="Nie in der Schüler-App, einer Nachricht oder der PDF. Einzelne Stellen: markieren und das Schloss tippen.",
  fr="Jamais dans l’appli de l’élève, un message ou le PDF. Passages isolés : les sélectionner et toucher le cadenas.",
  es="Nunca en la app del alumno, un mensaje o el PDF. Partes sueltas: márcalas y toca el candado.")
E("practice.lesson.already_closed",
  en="This lesson is finished already. What you change now counts from the next lesson; if something is missing, correct the lesson in the history.",
  de="Diese Stunde ist schon abgeschlossen. Was Sie jetzt ändern, gilt ab der nächsten Stunde; fehlt etwas, korrigieren Sie sie im Verlauf.",
  fr="Ce cours est déjà terminé. Ce que vous changez maintenant compte à partir du prochain cours ; s’il manque quelque chose, corrigez-le dans l’historique.",
  es="Esta clase ya está finalizada. Lo que cambies ahora cuenta desde la próxima clase; si falta algo, corrígela en el historial.")
E("archive.doc.private_notes", en="Notes only for me", de="Notizen nur für mich", fr="Notes pour moi seul",
  es="Notas solo para mí")
E("practice.prepare.failed", en="The preparation could not be saved completely.",
  de="Die Vorbereitung konnte nicht vollständig gespeichert werden.",
  fr="La préparation n’a pas pu être enregistrée entièrement.", es="No se pudo guardar toda la preparación.")
E("practice.task.save_failed", en="The task could not be saved.", de="Die Aufgabe konnte nicht gespeichert werden.",
  fr="Le devoir n’a pas pu être enregistré.", es="No se pudo guardar la tarea.")
E("practice.lesson.date_first", en="Choose the day first, then make the entries: save or cancel to change the day.",
  de="Erst den Tag wählen, dann eintragen: zum Wechseln speichern oder abbrechen.",
  fr="Choisissez d’abord le jour, puis saisissez : enregistrez ou annulez pour changer de jour.",
  es="Primero elige el día y luego anota: guarda o cancela para cambiar de día.")
E("practice.lesson.date_before_start", en="The lesson had not begun yet on that day: there is no lesson then.",
  de="Der Unterricht hat an diesem Tag noch nicht begonnen: dafür gibt es keine Stunde.",
  fr="Le cours n’avait pas encore commencé ce jour-là : il n’y a pas de cours.",
  es="La clase aún no había empezado ese día: no hay clase.")
E("practice.task.deleted_elsewhere", en="This task was deleted on another device meanwhile. It is not brought back.",
  de="Diese Aufgabe wurde inzwischen auf einem anderen Gerät gelöscht. Sie wird nicht wiederhergestellt.",
  fr="Cette tâche a été supprimée entre-temps sur un autre appareil. Elle n’est pas rétablie.",
  es="Esta tarea se eliminó entretanto en otro dispositivo. No se restablece.")
E("practice.lesson.date_after_end", en="The lesson has ended by then: there is no lesson on that day.",
  de="Der Unterricht ist an diesem Tag schon beendet: dafür gibt es keine Stunde.",
  fr="Le cours est déjà terminé ce jour-là : il n’y a pas de cours.",
  es="La clase ya ha terminado ese día: no hay clase.")
E("note.from_plan.failed", en="The note could not be made from the plan (it may have changed on another device).",
  de="Aus der Planung ließ sich keine Notiz machen (vielleicht wurde sie auf einem anderen Gerät geändert).",
  fr="Impossible de créer la note à partir de la préparation (elle a peut-être changé sur un autre appareil).",
  es="No se pudo crear la nota a partir de la planificación (quizá cambió en otro dispositivo).")
E("practice.catch_up", en="Enter a past lesson", de="Stunde nachtragen", fr="Saisir un cours passé", es="Anotar una clase pasada")
E("practice.catch_up.name", en="Enter a lesson before the end", de="Eine Stunde vor dem Ende nachtragen",
  fr="Saisir un cours avant la fin", es="Anotar una clase antes del final")
E("practice.catch_up.none", en="There was no lesson before the end.", de="Vor dem Ende gab es keine Stunde.",
  fr="Il n’y a pas eu de cours avant la fin.", es="No hubo ninguna clase antes del final.")
E("practice.reopen", en="Not finished after all", de="Doch nicht geschafft", fr="Finalement pas réussi",
  es="Al final no conseguido", c="takes back a task marked finished by mistake")
E("practice.read_only", en="This lesson has ended: its tasks are for reading only.",
  de="Dieser Unterricht ist beendet: die Aufgaben sind nur zum Lesen da.",
  fr="Ce cours est terminé : ses devoirs sont seulement à lire.", es="Esta clase ha terminado: sus tareas solo se pueden leer.")
E("note.private.failed", en="The note is saved, but “Only for me” could not be set.",
  de="Die Notiz ist gespeichert, aber „Nur für mich“ ließ sich nicht setzen.",
  fr="La note est enregistrée, mais « Pour moi seul » n’a pas pu être défini.",
  es="La nota se guardó, pero no se pudo marcar «Solo para mí».")
E("student.delete_kept_practice", en="The archive cannot hold tasks and lessons from test mode yet. So that nothing is lost, the student stays for now.",
  de="Aufgaben und Stunden aus dem Testmodus kann das Archiv noch nicht aufnehmen. Damit nichts verloren geht, bleibt der Schüler vorerst.",
  fr="L’archive ne peut pas encore contenir les devoirs et cours du mode test. Pour ne rien perdre, l’élève reste pour l’instant.",
  es="El archivo aún no puede guardar las tareas y clases del modo de prueba. Para no perder nada, el alumno se queda por ahora.")
E("practice.lesson.completed", en="Lesson finished today", de="Stunde heute abgeschlossen",
  fr="Cours terminé aujourd’hui", es="Clase finalizada hoy")
E("practice.lesson.finished", en="Lesson finished", de="Stunde abgeschlossen",
  fr="Cours terminé", es="Clase finalizada", c="Short confirmation after finishing a lesson")
E("practice.history.heading", en="Lesson history", de="Unterrichtsverlauf",
  fr="Historique des cours", es="Historial de clases")
E("practice.history.empty", en="No finished lessons yet", de="Noch keine abgeschlossenen Stunden",
  fr="Aucun cours terminé pour l’instant", es="Todavía no hay clases finalizadas")
E("practice.history.entry", en="Lesson of %1", de="Stunde vom %1", fr="Cours du %1", es="Clase del %1",
  c="Expandable entry of the lesson history; %1 = its date")
E("practice.history.no_tasks", en="No tasks in this lesson", de="Keine Aufgaben in dieser Stunde",
  fr="Aucun devoir dans ce cours", es="Ninguna tarea en esta clase")
E("idea.task.reorder", en="Move task (drag, or arrow keys): %1",
  de="Aufgabe verschieben (ziehen oder Pfeiltasten): %1",
  fr="Déplacer le devoir (glisser ou touches fléchées) : %1",
  es="Mover tarea (arrastrar o teclas de flecha): %1", c="Grip at a task; %1 = its title")
E("idea.point.reorder", en="Move point (drag, or arrow keys): %1",
  de="Punkt verschieben (ziehen oder Pfeiltasten): %1",
  fr="Déplacer le point (glisser ou touches fléchées) : %1",
  es="Mover punto (arrastrar o teclas de flecha): %1", c="Grip at a point; %1 = its text")
E("idea.points_new", src="%n new point(s)", en=["%n new point", "%n new points"], de=["%n neuer Punkt", "%n neue Punkte"],
  fr=["%n nouveau point", "%n nouveaux points"], es=["%n punto nuevo", "%n puntos nuevos"])
E("idea.points.done", en="done (%1)", de="erledigt (%1)", fr="terminés (%1)", es="hechos (%1)",
  c="Folded: the points of a task that are done; %1 = how many")
E("idea.fb.not_at_all", en="not practised at all", de="gar nicht geübt", fr="pas du tout travaillé", es="nada practicado")
E("idea.fb.little", en="hardly practised", de="kaum geübt", fr="peu travaillé", es="poco practicado")
E("idea.fb.some", en="practised some", de="etwas geübt", fr="un peu travaillé", es="algo practicado")
E("idea.fb.much", en="practised a lot", de="viel geübt", fr="beaucoup travaillé", es="muy practicado")
E("idea.fb.not_yet", en="not yet", de="noch nicht", fr="pas encore", es="todavía no")
E("idea.fb.so_so", en="so-so", de="geht so", fr="ça va", es="regular")
E("idea.fb.well", en="works well", de="klappt gut", fr="ça marche", es="sale bien")
E("idea.fb.none", en="no answer yet", de="noch keine Rückmeldung", fr="pas encore de réponse", es="aún sin respuesta")
E("idea.fb.of", en="%1 this week: %2", de="%1 diese Woche: %2", fr="%1 cette semaine : %2", es="%1 esta semana: %2",
  c="%1 = the student's first name, %2 = their answer (practised some, so-so)")
E("idea.tasks.heading", en="Tasks", de="Aufgaben", fr="Devoirs", es="Tareas")
E("idea.tasks.running", src="%n running", en=["%n running", "%n running"], de=["%n läuft", "%n laufen"],
  fr=["%n en cours", "%n en cours"], es=["%n en curso", "%n en curso"])
E("idea.tasks.count", src="%n task(s)", en=["%n task", "%n tasks"], de=["%n Aufgabe", "%n Aufgaben"],
  fr=["%n devoir", "%n devoirs"], es=["%n tarea", "%n tareas"])
E("idea.tasks.none", en="No running tasks.", de="Keine laufenden Aufgaben.", fr="Aucun devoir en cours.", es="Ninguna tarea en curso.")
E("idea.paused.count", en="Paused (%1)", de="Pausiert (%1)", fr="En pause (%1)", es="En pausa (%1)")
E("idea.done.count", en="Done (%1)", de="Geschafft (%1)", fr="Réussis (%1)", es="Logradas (%1)")
E("idea.until", en="until about %1", de="bis etwa %1", fr="jusqu’à environ %1", es="hasta aprox. %1", c="%1 = date")
E("idea.resume", en="Take up again", de="Wieder aufnehmen", fr="Reprendre", es="Retomar")
E("idea.resume.name", en="Take up again: %1", de="Wieder aufnehmen: %1", fr="Reprendre : %1", es="Retomar: %1")
E("idea.pause", en="Pause", de="Pausieren", fr="Mettre en pause", es="Pausar")
E("idea.pause.name", en="Pause: %1", de="Pausieren: %1", fr="Mettre en pause : %1", es="Pausar: %1")
E("idea.pause.until", en="Until about (optional)", de="Bis etwa (freiwillig)", fr="Jusqu’à environ (facultatif)",
  es="Hasta aprox. (opcional)")
E("idea.pause.over", en="The pause is over: %1", de="Pause vorbei: %1", fr="La pause est terminée : %1", es="La pausa terminó: %1")
E("idea.remove", en="Remove", de="Entfernen", fr="Retirer", es="Quitar")
E("idea.history", en="History", de="Verlauf", fr="Historique", es="Historial")
E("idea.next", en="Next lesson: %1", de="Nächste Stunde: %1", fr="Prochain cours : %1", es="Próxima clase: %1", c="%1 = date with weekday")
E("idea.week_passed", en="A week has passed.", de="Eine Woche ist vergangen.", fr="Une semaine a passé.", es="Ha pasado una semana.")
E("idea.week_passed.answered", en="A week has passed, %1 has practised and answered.",
  de="Eine Woche ist vergangen, %1 hat geübt und geantwortet.", fr="Une semaine a passé, %1 a travaillé et répondu.",
  es="Ha pasado una semana, %1 ha practicado y respondido.", c="%1 = the student's first name")
E("idea.log.new", en="New", de="Neu", fr="Nouveau", es="Nuevo", c="History of a lesson: this task is new (a colon and the task follow)")
E("idea.log.done", en="Done", de="Geschafft", fr="Réussi", es="Logrado")
E("idea.log.on", en="Goes on", de="Weiter", fr="Continue", es="Sigue")
E("idea.log.paused", en="Paused", de="Pausiert", fr="En pause", es="En pausa")
E("idea.log.resumed", en="Taken up again", de="Wieder aufgenommen", fr="Repris", es="Retomado")
E("idea.log.unchanged", en="no change", de="ohne Änderung", fr="sans changement", es="sin cambios")
E("idea.prepare", en="Prepare", de="Vorbereiten", fr="Préparer", es="Preparar")
E("idea.prepare.hint", en="What is due? In the lesson the same list opens. With the lock: only for me.",
  de="Was soll dran sein? In der Stunde öffnet sich dieselbe Liste. Mit Schloss: nur für mich.",
  fr="Qu’est-ce qui est prévu ? La même liste s’ouvre pendant le cours. Avec le cadenas : seulement pour moi.",
  es="¿Qué toca? En la clase se abre la misma lista. Con el candado: solo para mí.")
E("idea.prepare.hint_note", en="A few notes for the lesson. In the lesson they are in the note field, and you turn them into the note of the lesson.",
  de="Ein paar Notizen für die Stunde. In der Stunde stehen sie im Notizfeld, und Sie machen daraus die Notiz der Stunde.",
  fr="Quelques notes pour le cours. Pendant le cours elles sont dans le champ de note, et vous en faites la note du cours.",
  es="Unas notas para la clase. En la clase están en el campo de nota y las conviertes en la nota de la clase.")
E("idea.prepare.note", en="Preparation", de="Vorbereitung", fr="Préparation", es="Preparación",
  c="Label of the note field when a lesson is prepared for a student without tasks")
E("idea.lesson.hint_prepared", en="The note is what you prepared. Change it to what the lesson was.",
  de="Im Notizfeld steht Ihre Vorbereitung. Ändern Sie sie zu dem, was in der Stunde war.",
  fr="La note contient votre préparation. Modifiez-la selon ce qui s’est passé pendant le cours.",
  es="En la nota está tu preparación. Cámbiala por lo que hubo en la clase.")
E("idea.prepared.for", en="Prepared for %1", de="Vorbereitet für %1", fr="Préparé pour %1", es="Preparado para %1")
E("idea.lesson", en="Lesson", de="Stunde", fr="Cours", es="Clase", c="Button: write down a lesson (plus sign before it)")
E("idea.lesson.title", en="Lesson", de="Stunde", fr="Cours", es="Clase")
E("idea.lesson.hint", en="What is ticked is done. Everything else goes on.",
  de="Was abgehakt ist, ist geschafft. Alles andere läuft weiter.",
  fr="Ce qui est coché est réussi. Tout le reste continue.", es="Lo marcado está logrado. Todo lo demás sigue.")
E("idea.lesson.hint_note", en="Just the note, as today.", de="Nur die Notiz, wie heute.",
  fr="Seulement la note, comme aujourd’hui.", es="Solo la nota, como hoy.")
E("idea.section.prepared", en="Prepared", de="Vorbereitet", fr="Préparé", es="Preparado")
E("idea.section.also", en="Also open", de="Auch noch offen", fr="Aussi en cours", es="También en curso")
E("idea.section.running", en="Running tasks", de="Laufende Aufgaben", fr="Devoirs en cours", es="Tareas en curso")
E("idea.section.new", en="New tasks", de="Neue Aufgaben", fr="Nouveaux devoirs", es="Tareas nuevas")
E("idea.section.paused", en="Paused", de="Pausiert", fr="En pause", es="En pausa")
E("idea.section.extra", en="Besides · only for me", de="Außerdem · nur für mich", fr="En plus · seulement pour moi",
  es="Además · solo para mí")
E("idea.tick.done", en="Done: %1", de="Geschafft: %1", fr="Réussi : %1", es="Logrado: %1",
  c="Tick box of a whole task; %1 = its title")
E("idea.tick.all", en="Tick all", de="Alle abhaken", fr="Tout cocher", es="Marcar todas")
E("idea.tick.none", en="Untick all", de="Alle Haken weg", fr="Tout décocher", es="Desmarcar todas")
E("idea.due", en="due", de="dran", fr="prévu", es="toca", c="Preparation: this task is due in the lesson")
E("idea.due.name", en="Due: %1", de="Dran: %1", fr="Prévu : %1", es="Toca: %1")
E("idea.point.add", en="Add a point", de="Punkt hinzufügen", fr="Ajouter un point", es="Añadir un punto")
E("idea.point.add_private", en="Add a point, only for me", de="Punkt hinzufügen, nur für mich",
  fr="Ajouter un point, seulement pour moi", es="Añadir un punto, solo para mí")
E("idea.point.private", en="Only for me", de="Nur für mich", fr="Seulement pour moi", es="Solo para mí")
E("idea.point.add_button", en="Add the point", de="Punkt übernehmen", fr="Ajouter le point", es="Añadir el punto")
E("idea.task.add", en="New task", de="Neue Aufgabe", fr="Nouveau devoir", es="Tarea nueva")
E("idea.task.another", en="Another task", de="Weitere Aufgabe", fr="Autre devoir", es="Otra tarea")
E("idea.task.add_button", en="Add the task", de="Aufgabe übernehmen", fr="Ajouter le devoir", es="Añadir la tarea")
E("idea.extra.add", en="Another point, e.g. talk about new strings", de="Weiterer Punkt, z. B. neue Saiten ansprechen",
  fr="Autre point, p. ex. parler de nouvelles cordes", es="Otro punto, p. ej. hablar de cuerdas nuevas")
E("idea.extra.add_button", en="Add the point for me", de="Punkt für mich übernehmen", fr="Ajouter le point pour moi",
  es="Añadir el punto para mí")
E("idea.note.label", en="Note of the lesson · only for me", de="Notiz zur Stunde · nur für mich",
  fr="Note du cours · seulement pour moi", es="Nota de la clase · solo para mí")
E("idea.pupil.open", en="How %1 sees it in the app", de="So sieht es %1 in der App", fr="Ce que %1 voit dans l’application",
  es="Así lo ve %1 en la aplicación", c="%1 = the student's first name")
E("idea.pupil.hint", en="This is what %1 would see. An answer tapped here arrives on your side.",
  de="Das sähe %1. Eine Antwort, die Sie hier antippen, kommt bei Ihnen an.",
  fr="Voici ce que %1 verrait. Une réponse choisie ici arrive chez vous.",
  es="Esto vería %1. Una respuesta elegida aquí llega a usted.")
E("idea.pupil.running", en="In progress", de="Das läuft", fr="En cours", es="En curso")
E("idea.pupil.question", en="How did it go this week?", de="Wie lief es diese Woche?", fr="Comment ça s’est passé cette semaine ?",
  es="¿Cómo fue esta semana?")
E("idea.pupil.paused_hint", en="On pause for now: no question about them.", de="Liegt gerade: dazu wird nicht gefragt.",
  fr="En pause pour l’instant : pas de question à leur sujet.", es="En pausa por ahora: no se pregunta por ellas.")
E("idea.pupil.done", en="Done", de="Geschafft", fr="Réussi", es="Logrado")
# Changing tasks in between and putting the history right (the trial)
E("idea.task.edit", en="Change the task", de="Aufgabe ändern", fr="Modifier le devoir", es="Cambiar la tarea")
E("idea.task.edit.name", en="Change: %1", de="Ändern: %1", fr="Modifier : %1", es="Cambiar: %1", c="Pencil at a task; %1 = its title")
E("idea.task.fold.open", en="Unfold: %1", de="Aufklappen: %1", fr="Déplier : %1", es="Desplegar: %1",
  c="Chevron at a task; %1 = its title")
E("idea.task.fold.close", en="Fold: %1", de="Einklappen: %1", fr="Replier : %1", es="Plegar: %1",
  c="Chevron at an open task; %1 = its title")
E("idea.task.edit.hint", en="In between, without a lesson. What is new stands in the entry of the next lesson.",
  de="Zwischendurch, ohne Stunde. Was neu dazukommt, steht im Eintrag der nächsten Stunde.",
  fr="Entre deux cours. Ce qui est nouveau figure dans l’entrée du prochain cours.",
  es="Entre clases. Lo nuevo aparece en la entrada de la próxima clase.")
E("idea.task.title", en="Task", de="Aufgabe", fr="Devoir", es="Tarea")
E("idea.task.points", en="Points", de="Punkte", fr="Points", es="Puntos")
E("idea.task.point", en="Point", de="Punkt", fr="Point", es="Punto")
E("idea.point.done.name", en="Done: %1", de="Erledigt: %1", fr="Terminé : %1", es="Hecho: %1", c="Tick box of one point; %1 = its text")
E("idea.point.private.name", en="Only for me: %1", de="Nur für mich: %1", fr="Seulement pour moi : %1", es="Solo para mí: %1")
E("idea.remove.name", en="Remove: %1", de="Entfernen: %1", fr="Retirer : %1", es="Quitar: %1")
E("idea.task.delete", en="Delete the task", de="Aufgabe löschen", fr="Supprimer le devoir", es="Eliminar la tarea")
E("idea.task.delete.sure", en="Really delete? Tap again", de="Wirklich löschen? Noch einmal tippen",
  fr="Vraiment supprimer ? Touchez encore", es="¿Eliminar de verdad? Toque otra vez")
E("idea.entry.edit", en="Change the entry", de="Eintrag ändern", fr="Modifier l’entrée", es="Cambiar la entrada")
E("idea.entry.edit.name", en="Change the entry: %1", de="Eintrag ändern: %1", fr="Modifier l’entrée : %1", es="Cambiar la entrada: %1",
  c="Pencil at a lesson of the history; %1 = its date")
E("idea.entry.edit.hint", en="A changed text is changed at the task too. What you remove is undone there.",
  de="Ein geänderter Text ändert sich auch bei der Aufgabe. Was Sie entfernen, wird dort rückgängig gemacht.",
  fr="Un texte modifié l’est aussi dans le devoir. Ce que vous retirez y est annulé.",
  es="Un texto cambiado cambia también en la tarea. Lo que quite se deshace allí.")
E("idea.entry.undo.name", en="Remove: %1 %2", de="Entfernen: %1 %2", fr="Retirer : %1 %2", es="Quitar: %1 %2",
  c="%1 = New / Done / Paused, %2 = the task's title")
E("practice.prepare.make_lesson", en="Turn into a lesson", de="Stunde daraus machen", fr="En faire un cours", es="Convertir en clase",
  c="Button on the card of a preparation: opens the lesson window with it")
E("practice.prepare.take", en="Take into the lesson", de="In die Stunde übernehmen", fr="Reprendre dans le cours", es="Pasar a la clase")
E("practice.prepare.take_info", en="What is ticked goes into the note of the lesson, the rest stays prepared for the next lesson (%1). The chosen tasks come along by themselves.",
  de="Was angehakt ist, kommt in die Notiz der Stunde, der Rest bleibt für die nächste Stunde vorbereitet (%1). Die ausgewählten Aufgaben kommen von selbst mit.",
  fr="Ce qui est coché va dans la note du cours, le reste demeure préparé pour le cours suivant (%1). Les devoirs choisis suivent d’eux-mêmes.",
  es="Lo marcado pasa a la nota de la clase; el resto queda preparado para la próxima clase (%1). Las tareas elegidas se pasan solas.",
  c="%1 = date of the next lesson")
E("practice.prepare.closed", en="The lesson on that day is finished, the preparation is left over.", de="Die Stunde an dem Tag ist abgeschlossen, die Vorbereitung ist übrig.",
  fr="Le cours de ce jour est terminé, la préparation est restée.", es="La clase de ese día está finalizada; la preparación ha quedado pendiente.")
E("practice.prepare.discard.confirm", en="The preparation for %1 will be deleted. The chosen tasks stay, they are only no longer marked as due.",
  de="Die Vorbereitung für %1 wird gelöscht. Die ausgewählten Aufgaben bleiben, sie sind nur nicht mehr als „dran“ markiert.",
  fr="La préparation pour %1 sera supprimée. Les devoirs choisis restent, ils ne sont simplement plus marqués comme prévus.",
  es="Se eliminará la preparación para %1. Las tareas elegidas se conservan; solo dejan de estar marcadas.", c="%1 = plan.today_at or a date")
E("practice.second.title", en="There was a lesson today already", de="Heute gab es schon eine Stunde",
  fr="Il y a déjà eu un cours aujourd’hui", es="Hoy ya hubo una clase")
E("practice.second.text", en="Today’s lesson is finished. What would you like to do?",
  de="Die Stunde von heute ist abgeschlossen. Was möchten Sie tun?", fr="Le cours d’aujourd’hui est terminé. Que souhaitez-vous faire ?",
  es="La clase de hoy está finalizada. ¿Qué desea hacer?")
E("practice.second.new", en="Add another lesson", de="Weitere Stunde anlegen", fr="Ajouter un autre cours", es="Añadir otra clase")
E("practice.second.view", en="View this lesson", de="Diese Stunde ansehen", fr="Voir ce cours", es="Ver esta clase")
E("practice.history.nth", en="%1 · lesson %2", de="%1 · %2. Stunde", fr="%1 · cours %2", es="%1 · clase %2", c="Several lessons on one day: %1 = date, %2 = 1, 2 …")
E("sync.replace_loading", en="The data are being loaded. Please do not edit anything until then: open windows close when the data are replaced.",
  de="Die Daten werden geladen. Bitte bearbeiten Sie bis dahin nichts: Beim Ersetzen schließen sich offene Fenster.",
  fr="Les données sont en cours de chargement. Veuillez ne rien modifier d’ici là : les fenêtres ouvertes se fermeront lors du remplacement.",
  es="Se están cargando los datos. No edite nada mientras tanto: las ventanas abiertas se cerrarán al reemplazarlos.")
