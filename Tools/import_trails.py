"""Import the authored books after compiling the editor module."""
from pathlib import Path
import csv
import unreal as u
source=Path(__file__).resolve().with_name('Journeys.csv')
with source.open(encoding='utf-8-sig') as f:
    rows=list(csv.DictReader(f))
assert len(rows)==9 and len({r['Name'] for r in rows})==9 and all(len(r)==8 and all(r.values()) for r in rows)
library=u.EditorAssetLibrary
dst='/Game/Garden/DT_Journeys'
schema=u.load_object(None,'/Script/LotusIsle.TravelRow')
assert schema
if library.does_asset_exist(dst):
    table=u.load_asset(dst)
else:
    factory=u.DataTableFactory()
    factory.set_editor_property('struct',schema)
    table=u.AssetToolsHelpers.get_asset_tools().create_asset('DT_Journeys','/Game/Garden',u.DataTable,factory)
assert table and u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,source.read_text(encoding='utf-8-sig'),schema)
assert {str(k) for k in u.DataTableFunctionLibrary.get_data_table_row_names(table)} == {r['Name'] for r in rows}
assert library.save_loaded_asset(table,False)
u.log('TRAVEL DATATABLE READY rows=9')
