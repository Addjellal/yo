function setNumCursors(n, volet)
%SIMULINK.SDI.SETNUMCURSORS Montre zéro, un ou deux curseurs.
%   SIMULINK.SDI.SETNUMCURSORS(N) montre N curseurs, 0, 1 ou 2, sur les
%   tracés du volet Inspecter ; SIMULINK.SDI.SETNUMCURSORS(N,'compare') sur
%   ceux du volet Comparer. Un curseur déjà là garde sa place.
%
%   Exemple :
%      Simulink.sdi.setNumCursors(2);
%      [t1, t2] = Simulink.sdi.getCursorPositions;
%      t1 < t2                                  % true
%      Simulink.sdi.setNumCursors(0);
%
%   Voir aussi SIMULINK.SDI.SETCURSORPOSITIONS,
%   SIMULINK.SDI.GETCURSORPOSITIONS.
    if nargin < 2
        volet = 'inspect';
    end
    if ~(isnumeric(n) && isscalar(n) && any(n == [0 1 2]))
        error('MatLibre:sdi:Valeur', 'The number of cursors must be 0, 1, or 2.');
    end
    places = matlibre_sdi_curseurs(volet);
    if n < numel(places)
        places = places(1:n);
    elseif n > numel(places)
        if strcmpi(char(volet), 'compare')
            etendue = etendueComparee();
        else
            etendue = etendueTracee();
        end
        libres = etendue(1) + diff(etendue) * [0.25 0.75];
        if isempty(places)
            places = libres(1:n);
        else
            % le second va à droite du premier, ou à sa gauche s'il n'y a
            % plus de place
            autre = libres(2);
            if autre <= places
                autre = libres(1);
            end
            if autre == places
                autre = places + diff(etendue) / 4;
            end
            places = sort([places, autre]);
        end
    end
    matlibre_sdi_curseurs(volet, places);
end

% Les instants du résultat que montre le volet Comparer, à défaut de tous
% ceux de la comparaison ; [0 1] sans comparaison.
function e = etendueComparee()
    e = [Inf -Inf];
    r = matlibre_sdi_depot('lire', 'comparaison');
    resultats = {};
    if ~isempty(r)
        resultats = r.matlibre_resultats;
        choisi = matlibre_sdi_depot('lire', 'resultat');
        if choisi >= 1 && choisi <= numel(resultats) && ~isempty(resultats{choisi}.Diff)
            resultats = resultats(choisi);
        end
    end
    for d = resultats
        if ~isempty(d{1}.Diff)
            t = d{1}.Diff.Time;
            e = [min(e(1), t(1)), max(e(2), t(end))];
        end
    end
    if ~(e(1) < e(2))
        e = [0 1];
    end
end

% Les instants que couvrent les signaux tracés ; [0 1] sans tracé.
function e = etendueTracee()
    e = [Inf -Inf];
    for p = matlibre_sdi_depot('passages')
        for s = matlibre_sdi_arbre(p{1}.matlibre_signaux)
            if s{1}.Checked && s{1}.NumPoints > 0
                t = s{1}.matlibre_serie.Time;
                e = [min(e(1), t(1)), max(e(2), t(end))];
            end
        end
    end
    if ~(e(1) < e(2))
        e = [0 1];
    end
end
