# Pure, bounded version-2 receipt parser. No process/file access on import.
function ConvertFrom-EU5TooltipDetail([string[]]$Lines) {
    $fields=@{
        begin='v stage serial frequency buckets'
        scope='v stage serial phase site calls scopes nested proofs unscoped early memo scope_ticks proof_ticks semantic_ticks final_ticks ranges bytes max_proofs max_ranges failures dropped'
        failure='v stage serial phase site last scope epoch frame clause detail result node vt rds_reason rds_index rds_pass property category reader_step'
        provider='v stage serial phase ticks'
        end='v stage serial lines'
    }
    if($Lines.Count -gt 4368){throw 'DETAIL_TOO_MANY_LINES'}
    $receipts=[Collections.Generic.List[object]]::new()
    $seen=[Collections.Generic.HashSet[uint64]]::new()
    $current=$null
    foreach($line in $Lines) {
        if($line.Length -gt 1024 -or $line -cnotmatch '^v=2 stage=(begin|scope|failure|provider|end) '){throw 'DETAIL_SCHEMA'}
        $stage=$Matches[1];$names=$fields[$stage].Split(' ');$parts=$line.Split(' ')
        if($parts.Count -ne $names.Count){throw 'DETAIL_FIELDS'}
        $row=[ordered]@{}
        for($i=0;$i -lt $names.Count;$i++){
            $name=$names[$i];$part=$parts[$i]
            if(-not $part.StartsWith($name+'=',[StringComparison]::Ordinal)){throw 'DETAIL_FIELD_ORDER'}
            $value=$part.Substring($name.Length+1)
            if($name -eq 'stage'){$row[$name]=$value;continue}
            [uint64]$number=0
            if($name -eq 'vt'){
                if($value -cnotmatch '^[0-9a-f]{1,16}$' -or
                   -not [uint64]::TryParse($value,[Globalization.NumberStyles]::HexNumber,[Globalization.CultureInfo]::InvariantCulture,[ref]$number)){throw 'DETAIL_HEX'}
            }else{
                if($value -cnotmatch '^(0|[1-9][0-9]{0,19})$' -or -not [uint64]::TryParse($value,[ref]$number)){throw 'DETAIL_NUMBER'}
            }
            $row[$name]=$number
        }
        if(-not $row.serial){throw 'DETAIL_NO_SERIAL'}
        if($stage -eq 'begin'){
            if($current){$current.Complete=$false;$receipts.Add($current)}
            if(-not $seen.Add($row.serial) -or $seen.Count -gt 16 -or -not $row.frequency -or $row.buckets -gt 50){throw 'DETAIL_BEGIN'}
            $current=[ordered]@{Serial=$row.serial;Frequency=$row.frequency;ExpectedBuckets=$row.buckets;Complete=$false
                Rows=[Collections.Generic.List[object]]::new();Keys=[Collections.Generic.HashSet[string]]::new()
                Buckets=0;Providers=0;LineCount=0}
            continue
        }
        if(-not $current -or $current.Serial -ne $row.serial){throw 'DETAIL_REQUEST_MISMATCH'}
        if($stage -eq 'end'){
            if($row.lines -ne $current.LineCount -or $current.Buckets -ne $current.ExpectedBuckets -or $current.Providers -ne 17){throw 'DETAIL_INCOMPLETE_END'}
            foreach($key in @($current.Keys)){
                if($key -match '^f:(\d+):(\d+):([02])$' -and -not $current.Keys.Contains(('f:{0}:{1}:{2}' -f $Matches[1],$Matches[2],([int]$Matches[3]+1)))){throw 'DETAIL_FAILURE_PAIR'}
            }
            $current.Complete=$true;$receipts.Add($current);$current=$null;continue
        }
        if($stage -eq 'provider'){
            if($row.phase -gt 16 -or -not $current.Keys.Add('p:'+$row.phase)){throw 'DETAIL_PROVIDER'}
            ++$current.Providers
        }else{
            if($row.phase -gt 4 -or $row.site -gt 9){throw 'DETAIL_LOCATION'}
            $key='s:{0}:{1}' -f $row.phase,$row.site
            if($stage -eq 'scope'){
                if(-not $current.Keys.Add($key) -or $row.unscoped -gt $row.proofs -or $row.dropped -gt $row.failures){throw 'DETAIL_BUCKET'}
                ++$current.Buckets
            }else{
                if(-not $current.Keys.Contains($key) -or $row.last -gt 3 -or -not $row.clause -or $row.clause -gt 22 -or
                   -not $current.Keys.Add(('f:{0}:{1}:{2}' -f $row.phase,$row.site,$row.last))){throw 'DETAIL_FAILURE'}
                if(($row.last -band 1) -and -not $current.Keys.Contains(('f:{0}:{1}:{2}' -f $row.phase,$row.site,($row.last-1)))){throw 'DETAIL_FAILURE_ORDER'}
            }
        }
        ++$current.LineCount;$current.Rows.Add($row)
    }
    if($current){$receipts.Add($current)}
    # No totals across overlapping durations. Consumers keep phase/site rows.
    foreach($receipt in $receipts){$receipt.Remove('Keys');$receipt}
}
