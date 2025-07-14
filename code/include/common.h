/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __COMMON_H__
#define __COMMON_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdint.h>

#include "esp_timer.h"

/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/
#define UNUSED(x) (void)(x)
#define PACKED __attribute__((packed))
#define millis() (esp_timer_get_time()/1000)

typedef void (*Callback_Func)(void);
typedef bool (*Callback_Bool_Func)(void);
typedef uint32_t (*Write_Func)(const uint8_t *pData, uint32_t length);
typedef uint32_t (*Read_Func)(uint8_t *pData, uint32_t length);

#define TimeElapsed(t,n)		(((uint32_t) millis()) - (uint32_t)(t) >= (uint32_t)(n))
#define TimeNotElapsed(t,n)		(((uint32_t) millis()) - (uint32_t)(t) < (uint32_t)(n))
#define TimeElapsed64(t,n)		(millis() - (uint64_t)(t) >= (uint64_t)(n))
#define TimeNotElapsed64(t,n)	(millis() - (uint64_t)(t) < (uint64_t)(n))

/* Exported defines ----------------------------------------------------------*/

/* Exported functions ------------------------------------------------------- */


#ifdef __cplusplus
}
#endif

#endif // __COMMON_H__
