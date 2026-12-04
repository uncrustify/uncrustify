void register_callback(void (*const callback)(void))
{
   callback();
}

void register_volatile(void (*volatile callback)(void))
{
   callback();
}

void register_cv(void (*const volatile callback)(void))
{
   callback();
}

void register_plain(void (*callback)(void))
{
   callback();
}

void register_unnamed(void (*const)(void));
typedef void (*const Callback)(void);

struct Handler
{
   void fire();
};

void register_member(void (Handler::*const callback)(void));
