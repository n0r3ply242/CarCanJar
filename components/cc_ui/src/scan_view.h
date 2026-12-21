#pragma once
#include "cc_ui_priv.h"
#include "mb_view.h"
void scan_prompt(lv_obj_t *panel,lv_event_cb_t choose,lv_event_cb_t cancel);
void scan_view_create(lv_obj_t *panel);
void scan_view_update(const diag_view *v);
