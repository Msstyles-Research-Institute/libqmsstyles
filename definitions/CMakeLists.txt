install(
    FILES
        # Longhorn
        winlonghorn_4008.json winlonghorn_4039.json
        winlonghorn_4074.json winlonghorn_o13.json

        # Vista Betas
        winvistab1.json winvistab2.json
    DESTINATION
        ${CMAKE_INSTALL_FULL_DATADIR}/qmsstyles/definitions/
)
