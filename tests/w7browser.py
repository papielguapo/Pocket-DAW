from workflow_profile import *
for v in [5,6,7]:
    f=out/f'phases{v}.json'
    rows=[r for r in json.loads(f.read_text()) if r['label']!='browser']
    for model in ['dmg','cgb']:
        rows+=run((v,model,'browserClock'))
    f.write_text(json.dumps(rows))
