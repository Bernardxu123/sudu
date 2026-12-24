static const char *const kIconBodies[] = {
    R"SUDU(<rect x="3" y="4" width="18" height="16" rx="2.5"/><path d="M9 4v16"/><path d="M5.5 8.5h1.5M5.5 12h1.5"/>)SUDU", // sidebar
    R"SUDU(<path d="M3 7.5a2 2 0 0 1 2-2h4.2l1.8 2H19a2 2 0 0 1 2 2V17a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V7.5z"/>)SUDU", // folder
    R"SUDU(<path d="M2.5 6.5A2.5 2.5 0 0 1 5 4h5a2 2 0 0 1 2 2v13.5a1.5 1.5 0 0 0-1.5-1.5H5a2.5 2.5 0 0 1-2.5-2.5v-9z"/><path d="M21.5 6.5A2.5 2.5 0 0 0 19 4h-5a2 2 0 0 0-2 2v13.5a1.5 1.5 0 0 1 1.5-1.5H19a2.5 2.5 0 0 0 2.5-2.5v-9z"/>)SUDU", // book
    R"SUDU(<path d="M12 20h8"/><path d="M16.5 3.5a2.12 2.12 0 0 1 3 3L7 19l-4 1 1-4L16.5 3.5z"/>)SUDU", // edit
    R"SUDU(<circle cx="10.8" cy="10.8" r="6.3"/><path d="M20 20l-4.4-4.4"/>)SUDU", // search
    R"SUDU(<path d="M3.5 17.5L7.5 6.5l4 11"/><path d="M4.8 14h5.4"/><circle cx="16.8" cy="14.5" r="2.8"/><path d="M19.6 11.7v5.8"/>)SUDU", // match_case
    R"SUDU(<circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/>)SUDU", // settings
    R"SUDU(<path d="M19 20H5a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2h11l5 5v9a2 2 0 0 1-2 2z"/><polyline points="17 20 17 13 7 13 7 20"/><polyline points="7 4 7 8 14 8"/>)SUDU", // save
    R"SUDU(<path d="M7 5h6a3.5 3.5 0 0 1 0 7H7z"/><path d="M7 12h7a3.5 3.5 0 0 1 0 7H7z"/>)SUDU", // bold
    R"SUDU(<line x1="17" y1="5" x2="10" y2="5"/><line x1="14" y1="19" x2="7" y2="19"/><line x1="13.5" y1="5" x2="10.5" y2="19"/>)SUDU", // italic
    R"SUDU(<polyline points="16 17.5 21 12 16 6.5"/><polyline points="8 6.5 3 12 8 17.5"/>)SUDU", // code
    R"SUDU(<path d="M16 7.5C15.5 6 13.8 5 12 5c-2.5 0-4 1.3-4 3 0 1.3.8 2.2 2.2 2.7"/><path d="M8 16.5C8.5 18 10.2 19 12.2 19c2.5 0 4.3-1.3 4.3-3.2 0-1.1-.6-2-1.7-2.6"/><line x1="4" y1="12" x2="20" y2="12"/>)SUDU", // strike
    R"SUDU(<path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/>)SUDU", // link
    R"SUDU(<rect x="3" y="4" width="18" height="16" rx="2"/><line x1="3" y1="10" x2="21" y2="10"/><line x1="9" y1="10" x2="9" y2="20"/><line x1="15" y1="10" x2="15" y2="20"/>)SUDU", // table
    R"SUDU(<path d="M9 14L4 9l5-5"/><path d="M4 9h10.5a5.5 5.5 0 0 1 5.5 5.5 5.5 5.5 0 0 1-5.5 5.5H11"/>)SUDU", // undo
    R"SUDU(<path d="M15 14l5-5-5-5"/><path d="M20 9H9.5A5.5 5.5 0 0 0 4 14.5 5.5 5.5 0 0 0 9.5 20H13"/>)SUDU", // redo
    R"SUDU(<rect x="9" y="9" width="11" height="11" rx="2"/><path d="M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1"/>)SUDU", // copy
    R"SUDU(<polyline points="5 12.5 10 17.5 19 7"/>)SUDU", // check
    R"SUDU(<line x1="6" y1="6" x2="18" y2="18"/><line x1="18" y1="6" x2="6" y2="18"/>)SUDU", // close
    R"SUDU(<polyline points="6 15 12 9 18 15"/>)SUDU", // chevron_up
    R"SUDU(<polyline points="6 9 12 15 18 9"/>)SUDU", // chevron_down
    R"SUDU(<polyline points="9 6 15 12 9 18"/>)SUDU", // chevron_right
    R"SUDU(<polyline points="15 6 9 12 15 18"/>)SUDU", // chevron_left
    R"SUDU(<line x1="12" y1="5" x2="12" y2="19"/><line x1="5" y1="12" x2="19" y2="12"/>)SUDU", // plus
    R"SUDU(<line x1="5" y1="12" x2="19" y2="12"/>)SUDU", // minus
    R"SUDU(<path d="M17 4l3 3-3 3"/><path d="M4 7h16"/><path d="M7 20l-3-3 3-3"/><path d="M20 17H4"/>)SUDU", // replace
    R"SUDU(<line x1="4" y1="6" x2="20" y2="6"/><line x1="4" y1="12" x2="14" y2="12"/><line x1="4" y1="18" x2="17" y2="18"/>)SUDU", // align_left
    R"SUDU(<line x1="4" y1="6" x2="20" y2="6"/><line x1="7" y1="12" x2="17" y2="12"/><line x1="5" y1="18" x2="19" y2="18"/>)SUDU", // align_center
    R"SUDU(<line x1="4" y1="6" x2="20" y2="6"/><line x1="10" y1="12" x2="20" y2="12"/><line x1="7" y1="18" x2="20" y2="18"/>)SUDU", // align_right
    R"SUDU(<line x1="5" y1="12" x2="19" y2="12"/>)SUDU", // minimize
    R"SUDU(<rect x="5" y="5" width="14" height="14" rx="1.5"/>)SUDU", // maximize
    R"SUDU(<rect x="7" y="7" width="12" height="12" rx="1.5"/><path d="M5 15V6.5A1.5 1.5 0 0 1 6.5 5H15"/>)SUDU", // restore
    R"SUDU(<circle cx=\"12\" cy=\"12\" r=\"9\"/><path d=\"M3 12h18\"/><path d=\"M12 3a14 14 0 0 1 0 18\"/><path d=\"M12 3a14 14 0 0 0 0 18\"/>)SUDU", // lang
    R"SUDU(<line x1=\"8\" y1=\"3\" x2=\"6\" y2=\"21\"/><line x1=\"18\" y1=\"3\" x2=\"16\" y2=\"21\"/><line x1=\"3\" y1=\"8\" x2=\"21\" y2=\"8\"/><line x1=\"3\" y1=\"16\" x2=\"21\" y2=\"16\"/>)SUDU", // hash
    R"SUDU(<rect x=\"3\" y=\"4\" width=\"18\" height=\"16\" rx=\"2\"/><circle cx=\"8.5\" cy=\"9.5\" r=\"1.5\"/><path d=\"M21 16l-5-5L5 20\"/>)SUDU", // image
};
static const int kIconCount = 35;
