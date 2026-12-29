import shutil, time
base = '/home/explorer/eiquidus/views/'
stamp = time.strftime('%Y%m%d%H%M%S')

# 1) menus: Transparency + Guides after the API item (top menu and side menu)
p = base + 'layout.pug'; s = open(p).read()
if 'href=\'/transparency/\'' not in s:
    shutil.copy(p, p + '.bak-' + stamp)
    top_api = """                  li#info.nav-item
                    a.nav-link(href='/info')
                      span.fa-solid.fa-circle-info
                      span.margin-left-5 #{settings.localization.menu_api}
"""
    top_new = top_api + """                li#transparency.nav-item
                  a.nav-link(href='/transparency/')
                    span.fa-solid.fa-scale-balanced
                    span.margin-left-5 Transparency
                li#guides.nav-item
                  a.nav-link(href='/guides/')
                    span.fa-solid.fa-book-open
                    span.margin-left-5 Guides
"""
    side_api = """                li#info.nav-item(alt=settings.localization.menu_api, title=settings.localization.menu_api, data-bs-toggle='tooltip', data-bs-placement='right')
                  a.nav-link(href='/info')
                    span.nav-icon.fa-solid.fa-circle-info
                    span.margin-left-5 #{settings.localization.menu_api}
"""
    side_new = side_api + """              li#transparency.nav-item(alt='Transparency', title='Transparency', data-bs-toggle='tooltip', data-bs-placement='right')
                a.nav-link(href='/transparency/')
                  span.nav-icon.fa-solid.fa-scale-balanced
                  span.margin-left-5 Transparency
              li#guides.nav-item(alt='Guides', title='Guides', data-bs-toggle='tooltip', data-bs-placement='right')
                a.nav-link(href='/guides/')
                  span.nav-icon.fa-solid.fa-book-open
                  span.margin-left-5 Guides
"""
    assert s.count(top_api) == 1 and s.count(side_api) == 1, (s.count(top_api), s.count(side_api))
    s = s.replace(top_api, top_new).replace(side_api, side_new)
    open(p, 'w').write(s)

# 2) API page: BID supply & transparency section first
p = base + 'info.pug'; s = open(p).read()
if 'BID supply' not in s:
    shutil.copy(p, p + '.bak-' + stamp)
    anchor = "        - var hide_rpc_api_section"
    items = [
        ('Transparency dashboard', 'Live supply, premine allocations, vesting schedule and block rewards', '/transparency/'),
        ('Circulating supply', 'Coins in circulation: total supply minus locked premine (plain number)', '/api/supply/circulating'),
        ('Total supply', 'All BID that exist now (plain number)', '/api/supply/total'),
        ('Maximum supply', 'Hard cap of 500,000,000 BID, enforced by every node (plain number)', '/api/supply/max'),
        ('Locked supply', 'Premine still locked by vesting (plain number)', '/api/supply/locked'),
        ('Supply (all values)', 'Height, max, total, circulating, locked and allocations (JSON)', '/api/supply'),
        ('Premine allocations', 'The 6 allocation wallets with unlocked / locked amounts and next unlock (JSON)', '/api/allocations'),
        ('Vesting schedule', 'Every premine output with its unlock block (JSON)', '/api/vesting'),
    ]
    block = "        h3 BID supply &amp; transparency\n        p\n          em Live data from the BID blockchain, for CoinGecko, CoinMarketCap and anyone who wants to check\n        ul\n"
    for name, desc, url in items:
        block += f"          li\n            p\n              div.fw-bold {name}\n              div\n                em {desc}\n              a(href='{url}') #{{address}}{url}\n"
    block += "        hr\n"
    assert s.count(anchor) == 1
    s = s.replace(anchor, block + anchor, 1)
    open(p, 'w').write(s)
print('patched')
