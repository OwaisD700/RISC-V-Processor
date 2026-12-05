// Attach to the backing memory module wherever top instantiates it.
module pdf_histogram_probe(input logic [7:0] histogram [255:0]);
    import "DPI-C" function void pdf_read_bin(input int bin, input int count);
    final begin
        for (int bin = 0; bin < 256; bin++)
            pdf_read_bin(bin, int'(unsigned'(histogram[bin])));
    end
endmodule

bind main_mem pdf_histogram_probe pdf_probe(.histogram(mem['h1ff:'h100]));
