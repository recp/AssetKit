/*
 * Copyright (C) 2026 Recep Aslantas
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef assetkit_archive_h
#define assetkit_archive_h

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AkZipArchive AkZipArchive;

/* the caller keeps bytes valid and unchanged until ak_zip_close. */
AK_EXPORT
AkResult
ak_zip_open_memory(const void    *bytes,
                   size_t         size,
                   AkZipArchive **archive);

/* only allocates if the decoded entry fits limit. free the returned bytes. */
AK_EXPORT
AkResult
ak_zip_read_entry(AkZipArchive *archive,
                  const char   *name,
                  size_t        limit,
                  void        **bytes,
                  size_t       *size);

AK_EXPORT
void
ak_zip_close(AkZipArchive *archive);

#ifdef __cplusplus
}
#endif

#endif /* assetkit_archive_h */
