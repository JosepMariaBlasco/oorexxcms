cd /home/claude; timeout 200 python3 -u -I project/tools/vm370/cms.py -t 60 "$@" > esa/g.log 2>&1 < /dev/null; grep -v '^$' esa/g.log | cut -c1-100
