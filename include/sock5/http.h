/*
 * Copyright 2023 The Nodepp Project Authors. All Rights Reserved.
 *
 * Licensed under the MIT (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://github.com/NodeppOficial/nodepp/blob/main/LICENSE
 */

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_SOCK5_HTTP
#define NODEPP_SOCK5_HTTP

/*────────────────────────────────────────────────────────────────────────────*/

#include <nodepp/nodepp.h>
#include <nodepp/http.h>
#include "tcp.h"

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_SOCK5_FETCH_T
#define NODEPP_SOCK5_FETCH_T
namespace nodepp { struct sock5_fetch_t : public fetch_t { string_t proxy; };}
#endif

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { namespace sock5 { namespace http {

    inline promise_t<http_t,except_t> fetch ( const sock5_fetch_t& fetch, sock5_agent_t* opt=nullptr ) {
           auto agent = type::bind( opt==nullptr ? sock5_agent_t():*opt ); 
    return promise_t<http_t,except_t>([=]( res_t<http_t> res, rej_t<except_t> rej ){

        if( !url::is_valid( fetch.url ) ){ rej(except_t("invalid URL")); return; }
             url_t uri = url::parse( fetch.url );

        if( !fetch.query.empty() ){ uri.search=query::format(fetch.query); }
        string_t dip = uri.hostname ; fetch.headers["Host"] = dip;
        string_t dir = uri.pathname + uri.search + uri.hash;
        agent->proxy = fetch.proxy;

        auto skt = tcp_sock5_t ([=]( http_t cli ){ 

            cli.set_timeout ( fetch.timeout ); 
            cli.write_header( fetch, dir );

        stream::readable( cli, 0UL ).then([=]( http_t cli ){

            if( cli.read_header()==-1 ){
                rej(except_t("Could not connect to server"));
            }   res(cli);

        }).fail([=]( except_t /*unused*/ ){
            rej(except_t("Could not connect to server"));
        }); }, &agent );

        skt.onError([=]( except_t error ){ rej(error); });
        skt.connect( dip, uri.port );

    }); }

}}}

/*────────────────────────────────────────────────────────────────────────────*/

#endif

/*────────────────────────────────────────────────────────────────────────────*/