#ifndef DISPLAY_GOOGLE_CHECK_H
#define DISPLAY_GOOGLE_CHECK_H

void google_check_request(void);                    // Display task
void google_check_report(void);                     // Display task
void google_check_service(void);                    // Activity log task only: it owns GSheet
void google_check_log_result(const bool success);   // Activity log task only

#endif
