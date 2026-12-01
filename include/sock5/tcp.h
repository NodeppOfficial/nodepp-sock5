/*
 * Copyright 2023 The Nodepp Project Authors. All Rights Reserved.
 *
 * Licensed under the MIT (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://github.com/NodeppOficial/nodepp/blob/main/LICENSE
 */

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_SOCK5_TCP
#define NODEPP_SOCK5_TCP

/*────────────────────────────────────────────────────────────────────────────*/

#include <nodepp/tcp.h>

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_SOCK5_AGENT_T
#define NODEPP_SOCK5_AGENT_T
namespace nodepp { struct sock5_agent_t : public agent_t { string_t proxy; };}
#endif

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { class tcp_sock5_t {
private:

    using NODE_CLB = function_t<void,socket_t>;
    enum STATE : uchar {
         TCP_STATE_UNKNOWN   = 0b00000000,
         TCP_STATE_USED      = 0b00000001,
         TCP_STATE_CLOSED    = 0b00000010
    };

protected:

    struct NODE {
        uchar          state= 0;
        sock5_agent_t agent;
        NODE_CLB       func ;
    };  ptr_t<NODE> obj;

    ptr_t<char> htons( uint_16 host_short ) const noexcept {
        ptr_t<char> tmp( 3, '\0' );if( host_short >= 255 ) {
            tmp[0] = type::cast<char>( host_short >> 8 );
            tmp[1] = type::cast<char>( host_short >> 0 );
        } else {
            tmp[1] = type::cast<char>( host_short );
        } return tmp;
    }

public:

    event_t<socket_t>                     onConnect;
    event_t<ptr_t<tcp_sock5_t>,socket_t> onSocket ;
    event_t<>                             onClose  ;
    event_t<except_t>                     onError  ;
    event_t<socket_t>                     onOpen   ;

    /*─······································································─*/

   ~tcp_sock5_t() noexcept { if( obj.count() > 1 ){ return; } free(); }

    tcp_sock5_t( NODE_CLB _func, sock5_agent_t* opt=nullptr ) noexcept : obj( new NODE() ) {
        obj->agent = (opt==nullptr) ? sock5_agent_t() : *opt; 
        obj->func  = _func; obj->agent.conn_timeout = 0; /*-*/
    }

    tcp_sock5_t() noexcept : obj( new NODE() ) {}

    /*─······································································─*/

    bool is_closed() const noexcept { return obj->state & STATE::TCP_STATE_CLOSED; }
    void     close() const noexcept { free(); }

    /*─······································································─*/

    expected_t<tcp_sock5_t,except_t>
    connect( string_t host, int port, NODE_CLB clb=nullptr ) const noexcept {

        if( obj->state & STATE::TCP_STATE_CLOSED )
          { except_t err = "tcp connector is closed"; onError.emit(err); return err; } 
        if( obj->state & STATE::TCP_STATE_USED )
          { except_t err = "tcp connector is used"  ; onError.emit(err); return err; } 

        auto prxy  = dns::lookup( obj->agent.proxy );

        if( prxy.null() ){ 
            except_t err = "Error Proxy not found";
            onError.emit(err); return err; 
        }

        socket_t sk; obj->state= STATE::TCP_STATE_USED;
        sk.AF      = prxy[0].family;
        sk.SOCK    = SOCK_STREAM;
        sk.IPPROTO = IPPROTO_TCP; 

        if( sk.socket( prxy[0].address, url::port( obj->agent.proxy ) )==-1 ){ 
            except_t err = "Error while creating TCP";
            onError.emit(err); return err; 
        }   sk.set_sockopt( obj->agent );
        
        if( sk.connect()==-1 ){
            auto err = "Error while connecting TCP";
            onError.emit(err); return except_t(err);
        }

        int len = type::cast<int>( host.size() );
        auto self = type::bind( this );

        sk.write( ptr_t<char>({ 0x05, 0x01, 0x00, 0x00 }) );
        if( sk.read(2)!=ptr_t<char>({ 0x05, 0x00, 0x00 }) ){
            auto err = "Error while Handshaking Sock5";
            onError.emit( err ); return except_t(err);
        }

        string_t data = string_t( ptr_t<char>({ 0x05, 0x01, 0x00, 0x03, 0x00 }) )
                      + string_t( ptr_t<char>({ len, 0x00 }) ) + string_t( host ) 
                      + string_t( htons( port ) ); sk.write(data);
            
        stream::readable( sk, 0UL )
        
        .fail([=]( except_t err ){ self->onError.emit(err); })
        .then([=]( socket_t cli ){ cli.read();
            
            clb(cli); self->onSocket.emit( self, cli ); 
            /*-----*/ self->obj->func(cli);

            if( cli.is_available() ){ 
                cli.onOpen     .emit(   );
                self->onOpen   .emit(cli); 
                self->onConnect.emit(cli); 
            }

        });
    
    return *this; }

    /*─······································································─*/

    void free() const noexcept {
        if( is_closed() ){ return; }
        obj->state = STATE::TCP_STATE_CLOSED; 
        onConnect.clear(); onSocket.clear();
        onError  .clear(); onOpen  .clear();
        onClose  .emit ();
    }

};}

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { namespace sock5 { namespace tcp {

    inline tcp_sock5_t client( sock5_agent_t* opt=nullptr ){
        auto skt = tcp_sock5_t( nullptr, opt ); return skt;
    }

}}}

/*────────────────────────────────────────────────────────────────────────────*/

#endif

/*────────────────────────────────────────────────────────────────────────────*/